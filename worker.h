#pragma once
#include <QtWidgets>
#include <atomic>
#include <exception>
#include <functional>

template <class Fn>
inline bool runBackground(QWidget *parent, const QString &title, int maximum,
                          Fn &&fn) {
  QProgressDialog progress(title, "Cancel", 0, qMax(1, maximum), parent);
  progress.setWindowModality(Qt::ApplicationModal);
  progress.setMinimumDuration(250);
  progress.setAutoClose(false);
  progress.setAutoReset(false);
  std::atomic<bool> canceled{false};
  QMetaObject::Connection cancelConn = QObject::connect(
      &progress, &QProgressDialog::canceled, [&] { canceled.store(true); });
  std::exception_ptr err;
  QEventLoop loop;
  QThread *thread = QThread::create([&] {
    auto report = [&](int value, int total) {
      if (canceled.load())
        return false;
      QMetaObject::invokeMethod(
          &progress,
          [&progress, value, total] {
            if (total > 0 && progress.maximum() != total)
              progress.setMaximum(total);
            progress.setValue(value);
          },
          Qt::QueuedConnection);
      return !canceled.load();
    };
    try {
      fn(report);
    } catch (...) {
      err = std::current_exception();
    }
  });
  QObject::connect(thread, &QThread::finished, &loop, &QEventLoop::quit);
  thread->start();
  loop.exec();
  thread->wait();
  delete thread;
  const bool wasCanceled = canceled.load();
  QObject::disconnect(cancelConn);
  progress.reset();
  progress.close();
  if (err)
    std::rethrow_exception(err);
  return !wasCanceled;
}
