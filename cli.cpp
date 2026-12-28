#include "album.h"
#include "proofing.h"
int main(int argc, char **argv) {
  QGuiApplication app(argc, argv);
  auto a = app.arguments();
  try {
    require(a.size() >= 3, "Usage: omega-photobook-cli "
                           "validate|preflight|export PROJECT [options]");
    auto b = Book::open(a[2]);
    auto opt = [&](QString key) {
      int i = a.indexOf(key);
      require(i >= 3 && i + 1 < a.size(), "Missing " + key);
      return a[i + 1];
    };
    if (a[1] == "validate") {
      b.check();
      qInfo() << "Valid pages:" << b.pages();
      return 0;
    }
    if (a[1] == "preflight") {
      QFile f(opt("--profile"));
      require(f.open(QIODevice::ReadOnly), "Cannot open profile");
      auto profile = QJsonDocument::fromJson(f.readAll()).object();
      int ppi = profile["minPpi"].toInt();
      require(ppi >= 72 && ppi <= 1200 && profile.size() == 1,
              "Supported proof profile: minPpi only");
      auto issues = b.check(ppi);
      auto data =
          QJsonDocument(
              QJsonObject{{"pages", b.pages()},
                          {"warnings", QJsonArray::fromStringList(issues)},
                          {"pressCertified", false}})
              .toJson();
      QSaveFile out(opt("--report"));
      require(QFileInfo(out.fileName()) != QFileInfo(a[2]) &&
                  QFileInfo(out.fileName()) != QFileInfo(f.fileName()) &&
                  out.open(QIODevice::WriteOnly) &&
                  out.write(data) == data.size() && out.commit(),
              "Report write failed");
      return issues.empty() ? 0 : 2;
    }
    require(a[1] == "export", "Unknown command");
    auto path = opt("--output"), preset = opt("--preset");
    if ((preset == "proof" || preset == "proof-spreads") &&
        path.endsWith(".pdf", Qt::CaseInsensitive) &&
        QFileInfo(path) != QFileInfo(a[2]))
      b.proof(path, preset == "proof-spreads");
    else if (preset == "client-html" &&
             path.endsWith(".html", Qt::CaseInsensitive) &&
             QFileInfo(path) != QFileInfo(a[2]))
      exportClientProofHtml(b, path, QFileInfo(a[2]).completeBaseName());
    else if (preset == "lab-spreads" || preset == "lab-pages")
      b.lab(path, 300, preset == "lab-pages");
    else
      throw std::runtime_error(
          "Use proof or proof-spreads with a PDF path, client-html with an "
          "HTML path, or lab-pages / lab-spreads with a new directory");
    return 0;
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
