#include "production.h"
int main(int argc, char **argv) {
  QGuiApplication app(argc, argv);
  try {
    Book b;
    b.width = 50000;
    b.height = 50000;
    Frame frame{"", {0, 0, 50000, 50000}};
    require(positionFaces(frame, {2000, 1000}, {{.81, .4, .1, .1}}, 0) &&
                frame.x > .8,
            "Face lost");
    require(!positionFaces(frame, {2000, 1000},
                           {{.05, .4, .1, .1}, {.9, .4, .1, .1}}, 0),
            "Group clipping not flagged");
    QImage img(1600, 800, QImage::Format_RGB32);
    img.fill(QColor("#e53017"));
    require(detectFaces(img.scaled(384, 192)).empty(), "Flat face");
    if (argc > 1) {
      QImage test(argv[1]);
      auto faces = detectFaces(test.scaled(384, 384));
      qInfo() << faces;
      require(!faces.empty(), "No face");
    }
    QByteArray data;
    QBuffer buf(&data);
    buf.open(QIODevice::WriteOnly);
    img.save(&buf, "PNG");
    auto key = b.add("red.png", data);
    b.sheets[1].frames.append(Frame{key, QRect(0, 0, 100000, 50000)});
    Binding spec;
    spec.caliper = 120;
    require(spec.spine(b) == 120, "Caliper");
    spec.kind = Binding::Case;
    spec.board = 2000;
    spec.hinge = 6000;
    spec.wrap = 10000;
    require(spec.spine(b) == 4120 && spec.coverWidth(b) == 136120,
            "Case geometry");
    spec.kind = Binding::Layflat;
    spec.caliper = 0;
    spec.block = 6000;
    require(spec.spine(b) == 10000, "Block");
    bool rejected = false;
    try {
      Binding saddle;
      saddle.kind = Binding::Saddle;
      saddle.spine(b);
    } catch (...) {
      rejected = true;
    }
    require(rejected, "Saddle parity");
    QString profile = "/usr/share/color/icc/ghostscript/default_cmyk.icc";
    if (QFileInfo::exists(profile)) {
      QString dir = "press-" + uid();
      exportPress(b, spec, profile, dir);
      qInfo() << dir;
      require(QFileInfo(dir + "/cover.pdf").size() > 5000, "No cover");
      spec.kind = Binding::Case;
      exportPress(b, spec, profile, dir + "-case");
    }
    return 0;
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
