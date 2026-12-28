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
    Frame foldFrame{"", {0, 0, 100000, 50000}};
    foldFrame.x = 0.5;
    require(faceCrossesFold(foldFrame, {2000, 1000}, {{.47, .4, .06, .1}},
                            50000),
            "Expected fold crossing warning");
    Frame wideFold{"", {0, 0, 100000, 50000}};
    require(positionFaces(wideFold, {3000, 1000}, {{.46, .4, .08, .12}}, 50000) &&
                !faceCrossesFold(wideFold, {3000, 1000}, {{.46, .4, .08, .12}},
                                 50000),
            "Face should move off center fold crease");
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
      QString desc;
      QImage vivid(64, 64, QImage::Format_RGB32);
      vivid.fill(QColor(0, 255, 180));
      QImage proofed = softProofImage(vivid, profile, false, &desc);
      QImage gamut = softProofImage(vivid, profile, true);
      require(!proofed.isNull() && !gamut.isNull() && !desc.isEmpty(),
              "Soft proof transform failed");
      Element blackHeading;
      blackHeading.type = 0;
      blackHeading.rect = QRect(4000, 4000, 80000, 14000);
      blackHeading.text = "Wedding Story";
      blackHeading.color = QColor("#000000");
      blackHeading.points = 18;
      b.sheets[1].elements.append(blackHeading);
      Element accentText = blackHeading;
      accentText.rect = QRect(4000, 22000, 80000, 12000);
      accentText.text = "Jaipur 2026";
      accentText.color = QColor("#8c2d3f");
      accentText.points = 12;
      b.sheets[1].elements.append(accentText);
      Element foilTitle = blackHeading;
      foilTitle.rect = QRect(4000, 35000, 80000, 10000);
      foilTitle.text = "ROYAL EDITION";
      foilTitle.color = QColor("#c89b3c");
      foilTitle.points = 11;
      foilTitle.spotFinish = int(SpotFinish::GoldFoil);
      b.sheets[1].elements.append(foilTitle);
      spec.spineTitle = "AARAV";
      QString dir = "press-" + uid();
      exportPress(b, spec, profile, dir);
      qInfo() << dir;
      require(QFileInfo(dir + "/cover.pdf").size() > 5000, "No cover");
      QFile jobFile(dir + "/job.json");
      require(jobFile.open(QIODevice::ReadOnly), "Read job.json");
      auto job = QJsonDocument::fromJson(jobFile.readAll()).object();
      require(job["vectorText"].toBool() && job["kOnlyBlack"].toBool() &&
                  job["pdfX4"].toBool() &&
                  !job["outputIntent"].toString().isEmpty() &&
                  job["spotPlates"].toArray().contains("Gold_Foil"),
              "PDF/X-4 and spot plate flags recorded in job.json");
      auto verifyVectorPdf = [](const QString &pdfPath, bool expectKBlack,
                                bool expectSpot) {
        QFile pdf(pdfPath);
        require(pdf.open(QIODevice::ReadOnly), "Open CMYK PDF");
        QByteArray raw = pdf.readAll();
        require(raw.contains("/OutputIntents") &&
                    raw.contains("/GTS_PDFX") &&
                    raw.contains("/Metadata") &&
                    raw.contains("/Trapped /False") &&
                    raw.contains("GTS_PDFXVersion") &&
                    raw.contains("/ID ["),
                "Missing PDF/X-4 markers in " + pdfPath);
        if (expectSpot)
          require(raw.contains("/Separation /Gold_Foil") &&
                      raw.contains("/GS_OP"),
                  "Missing Gold_Foil separation in " + pdfPath);
        bool foundVector = false, foundKBlack = false, foundSpotOp = false;
        int pos = 0;
        while ((pos = raw.indexOf("/Filter /FlateDecode /Length ", pos)) >= 0) {
          int sStart = raw.indexOf("stream\n", pos);
          if (sStart < 0)
            break;
          sStart += 7;
          int sEnd = raw.indexOf("\nendstream", sStart);
          if (sEnd < 0)
            break;
          QByteArray body = raw.mid(sStart, sEnd - sStart);
          QByteArray withSize(4, '\0');
          // Only inspect page content streams (small/medium vs large image stream)
          if (body.size() < 200000) {
            int n = int(body.size());
            for (int guess : {n * 4, n * 12, n * 32, 1024 * 1024}) {
              withSize[0] = char((guess >> 24) & 0xff);
              withSize[1] = char((guess >> 16) & 0xff);
              withSize[2] = char((guess >> 8) & 0xff);
              withSize[3] = char(guess & 0xff);
              QByteArray inflated = qUncompress(withSize + body);
              if (!inflated.isEmpty()) {
                if (inflated.contains(" m\n") &&
                    (inflated.contains(" c\n") || inflated.contains(" l\n")) &&
                    (inflated.contains(" f\n") || inflated.contains(" f*\n")))
                  foundVector = true;
                if (inflated.contains("0 0 0 1.0000 k\n"))
                  foundKBlack = true;
                if (inflated.contains("/GS_OP gs\n/CS_Gold_Foil cs 1 scn\n"))
                  foundSpotOp = true;
                break;
              }
            }
          }
          pos = sEnd + 10;
        }
        require(foundVector, "Expected vector glyph paths in " + pdfPath);
        if (expectKBlack)
          require(foundKBlack, "Expected pure K-only black in " + pdfPath);
        if (expectSpot)
          require(foundSpotOp, "Expected spot foil operator in " + pdfPath);
      };
      verifyVectorPdf(dir + "/interior.pdf", true, true);
      verifyVectorPdf(dir + "/cover.pdf", false, false);
      spec.kind = Binding::Case;
      exportPress(b, spec, profile, dir + "-case");
      verifyVectorPdf(dir + "-case/interior.pdf", true, true);
    }
    return 0;
  } catch (std::exception &e) {
    qCritical() << e.what();
    return 1;
  }
}
