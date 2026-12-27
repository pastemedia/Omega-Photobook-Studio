#include "production.h"
#include <lcms2.h>
int Binding::spine(const Book &b) const {
  int leaves = b.sheets.size() - 2;
  require(kind >= Perfect && kind <= Saddle && leaves >= 1 && caliper >= 0 &&
              caliper <= 3000 && block >= 0 && block <= 150000 && board >= 0 &&
              board <= 10000 && hinge >= 0 && hinge <= 25000 && wrap >= 0 &&
              wrap <= 40000 && bleed >= 0 && bleed <= 15000 &&
              adjust >= -20000 && adjust <= 20000,
          "Invalid binding dimensions");
  if (kind == Saddle) {
    require(leaves % 2 == 0,
            "Saddle stitch needs a multiple of four interior pages.");
    require(
        !block && !caliper && !adjust && !board && !wrap && !hinge &&
            spineTitle.isEmpty(),
        "Saddle stitch requires zero thickness settings and no spine title.");
    return 0;
  }
  require(kind == Case || kind == Layflat || (!board && !hinge && !wrap),
          "Perfect binding has no boards, hinge or turn-in.");
  require(kind != Case || board > 0, "Measure the cover board thickness.");
  require(kind != Layflat || block > 0, "Layflat requires a measured block.");
  require((block > 0) != (caliper > 0),
          "Provide either a measured block or sheet caliper.");
  int result = (block ? block : leaves * caliper) + 2 * board + adjust;
  require(result > 0 && result <= 150000, "Check spine size and allowance.");
  require(spineTitle.isEmpty() || result >= 5000,
          "Spine title needs at least 5 mm.");
  return result;
}
int Binding::coverWidth(const Book &b) const {
  return 2 * b.width + spine(b) + 2 * (wrap + hinge);
}
QJsonObject Binding::report(const Book &b) const {
  int s = spine(b);
  return {
      {"binding", QStringList{"Perfect", "Case", "Layflat", "Saddle"}.at(kind)},
      {"unit", "um"},
      {"interiorPages", b.pages() - 2},
      {"leaves", b.pages() / 2 - 1},
      {"caliper", caliper},
      {"measuredBlock", block},
      {"board", board},
      {"hinge", hinge},
      {"turnIn", wrap},
      {"adjustment", adjust},
      {"spine", s},
      {"coverWidth", coverWidth(b)},
      {"coverHeight", b.height + 2 * wrap},
      {"pageWidth", b.width},
      {"pageHeight", b.height},
      {"bleed", bleed},
      {"spineStart", wrap + b.width + hinge},
      {"frontStart", wrap + b.width + 2 * hinge + s},
      {"dpi", 300}};
}
namespace {
struct Conversion {
  QByteArray bytes;
  using Profile = std::unique_ptr<void, decltype(&cmsCloseProfile)>;
  Profile src{cmsCreate_sRGBProfile(), cmsCloseProfile},
      dst{nullptr, cmsCloseProfile};
  std::unique_ptr<void, decltype(&cmsDeleteTransform)> transform{
      nullptr, cmsDeleteTransform};
  Conversion(QString path) {
    QFile file(path);
    require(file.open(QIODevice::ReadOnly) && file.size() > 128 &&
                file.size() <= 32 * 1024 * 1024,
            "Select a valid printer ICC file");
    bytes = file.readAll();
    dst.reset(cmsOpenProfileFromMem(bytes.data(), bytes.size()));
    require(src && dst && cmsGetColorSpace(dst.get()) == cmsSigCmykData &&
                cmsGetDeviceClass(dst.get()) == cmsSigOutputClass,
            "Requires a CMYK output profile");
    transform.reset(cmsCreateTransform(
        src.get(), TYPE_RGB_8, dst.get(), TYPE_CMYK_8,
        INTENT_RELATIVE_COLORIMETRIC, cmsFLAGS_BLACKPOINTCOMPENSATION));
    require(bool(transform), "Cannot create ICC conversion");
  }
};
QByteArray num(int n) { return QByteArray::number(n); }
QByteArray pt(int um) { return QByteArray::number(um * 72. / 25400, 'f', 5); }
// One color-managed image per page. No PDF/X claim. Stream compressed
// page objects in order and only retain their offsets for the xref.
class Pdf {
  QFile out;
  QList<qint64> offsets;
  void write(const QByteArray &data) {
    require(out.write(data) == data.size(), "PDF write failed");
  }
  void object(QByteArray body) {
    offsets << out.pos();
    write(num(offsets.size()) + " 0 obj\n" + body + "\nendobj\n");
  }
  void stream(QByteArray attrs, const QByteArray &bytes) {
    offsets << out.pos();
    write(num(offsets.size()) + " 0 obj\n<< " + attrs + " /Length " +
          num(bytes.size()) + " >>\nstream\n");
    write(bytes);
    write("\nendstream\nendobj\n");
  }

public:
  Pdf(QString path, int count, const Conversion &c) : out(path) {
    require(out.open(QIODevice::WriteOnly), "Cannot stage PDF");
    write("%PDF-1.6\n%\xe2\xe3\xcf\xd3\n");
    object("<< /Type /Catalog /Pages 2 0 R >>");
    QByteArray kids;
    for (int i = 0; i < count; i++)
      kids += num(4 + i * 3) + " 0 R ";
    object("<< /Type /Pages /Count " + num(count) + " /Kids [" + kids + "] >>");
    stream("/N 4 /Alternate /DeviceCMYK", c.bytes);
  }
  void page(QImage &rgb, int width, int height, int bleed,
            const Conversion &c) {
    int id = offsets.size() + 1;
    auto w = pt(width + 2 * bleed), h = pt(height + 2 * bleed), m = pt(bleed);
    QByteArray box = "[0 0 " + w + " " + h + "]";
    object("<< /Type /Page /Parent 2 0 R /MediaBox " + box + " /BleedBox " +
           box + " /TrimBox [" + m + " " + m + " " + pt(width + bleed) + " " +
           pt(height + bleed) + "] /Resources << /XObject << /Im " +
           num(id + 2) + " 0 R >> >> /Contents " + num(id + 1) + " 0 R >>");
    stream("", "q " + w + " 0 0 " + h + " 0 0 cm /Im Do Q");
    QByteArray ink(rgb.width() * rgb.height() * 4, Qt::Uninitialized);
    for (int y = 0; y < rgb.height(); y++)
      cmsDoTransform(c.transform.get(), rgb.constScanLine(y),
                     ink.data() + 4 * y * rgb.width(), rgb.width());
    int x = rgb.width(), y = rgb.height();
    rgb = QImage();
    auto packed = qCompress(ink, 3);
    require(packed.size() > 4, "Compression failed");
    packed.remove(0, 4);
    stream("/Type /XObject /Subtype /Image /Width " + num(x) + " /Height " +
               num(y) +
               " /ColorSpace [/ICCBased 3 0 R] /BitsPerComponent 8 /Filter "
               "/FlateDecode",
           packed);
  }
  void finish() {
    auto at = out.pos();
    require(at < 10000000000LL, "PDF exceeds size limit");
    auto size = num(offsets.size() + 1);
    write("xref\n0 " + size + "\n0000000000 65535 f \n");
    for (auto off : offsets)
      write(QByteArray::number(off).rightJustified(10, '0') + " 00000 n \n");
    write("trailer\n<< /Size " + size + " /Root 1 0 R >>\nstartxref\n" +
          QByteArray::number(at) + "\n%%EOF\n");
    require(out.flush(), "Cannot flush PDF");
    out.close();
  }
};
} // namespace
void exportPress(const Book &b, const Binding &spec, QString icc, QString dir,
                 std::function<bool(int, int)> progress) {
  auto report = spec.report(b);
  auto issues = b.check(250);
  require(issues.isEmpty(), "Resolve before print:\n" + issues.join("\n"));
  require(!QFileInfo::exists(dir), "Choose a new delivery folder.");
  Conversion c(icc);
  QTemporaryDir stage(QFileInfo(dir).absolutePath() + "/.press-XXXXXX");
  require(stage.isValid(), "Cannot stage print job");
  int bleed = spec.bleed, spine = spec.spine(b), wrap = spec.wrap;
  bool pairs = spec.kind == Binding::Layflat;
  int count = (b.pages() - 2) / (pairs ? 2 : 1);
  Pdf cover(stage.filePath("cover.pdf"), 1, c),
      inside(stage.filePath("interior.pdf"), count, c);
  for (int k = 0; k <= count; k++) {
    require(!progress || progress(k, count + 1), "Export cancelled.");
    int w = k ? b.width * (pairs ? 2 : 1) : spec.coverWidth(b),
        h = k ? b.height : b.height + 2 * wrap;
    auto px = [](int um) { return qRound(um * 300. / 25400); };
    int nx = px(w + bleed * 2), ny = px(h + bleed * 2);
    require(qint64(nx) * ny <= 80000000, "Sheet exceeds 80 MP export limit.");
    QImage rgb(nx, ny, QImage::Format_RGB888);
    require(!rgb.isNull(), "Insufficient memory");
    rgb.fill(Qt::white);
    QPainter p(&rgb);
    p.scale(double(nx) / (w + 2 * bleed), double(ny) / (h + 2 * bleed));
    p.translate(bleed, bleed);
    if (k) {
      int i = pairs ? k : 1 + (k - 1) / 2;
      p.translate(!pairs && k % 2 == 0 ? -b.width : 0, 0);
      b.draw(p, i, false);
    } else {
      auto theme = themes().at(b.sheets.first().theme);
      p.fillRect(QRect(0, 0, w, h), QColor(theme.paper));
      p.save();
      p.translate(wrap, wrap);
      b.draw(p, b.sheets.size() - 1, false);
      p.translate(b.width + spine + 2 * spec.hinge, 0);
      b.draw(p, 0, false);
      p.restore();
      if (!spec.spineTitle.isEmpty()) {
        p.translate(w / 2, h / 2);
        p.rotate(90);
        QFont font(theme.font);
        font.setPixelSize(qMin(8000, spine / 2));
        p.setFont(font);
        p.setPen(QColor(theme.ink));
        require(QFontMetricsF(font).horizontalAdvance(spec.spineTitle) <
                    b.height - 10000,
                "Spine title is too long");
        p.drawText(QRect(-b.height / 2, -spine / 2, b.height, spine),
                   Qt::AlignCenter, spec.spineTitle);
      }
    }
    p.end();
    // Extend edge pixels outside trim without rescaling the artwork.
    int gap = px(bleed);
    for (int y = gap; y < ny - gap; y++) {
      auto row = rgb.scanLine(y);
      for (int x = 0; x < gap; x++) {
        memcpy(row + x * 3, row + gap * 3, 3);
        memcpy(row + (nx - 1 - x) * 3, row + (nx - 1 - gap) * 3, 3);
      }
    }
    for (int y = 0; y < gap; y++) {
      memcpy(rgb.scanLine(y), rgb.constScanLine(gap), nx * 3);
      memcpy(rgb.scanLine(ny - y - 1), rgb.constScanLine(ny - gap - 1), nx * 3);
    }
    (k ? inside : cover).page(rgb, w, h, bleed, c);
  }
  cover.finish();
  inside.finish();
  report["iccSHA256"] = digest(c.bytes);
  report["intent"] = "relative colorimetric + black point compensation";
  report["interiorMode"] = pairs ? "spreads" : "single pages";
  report["bleedMethod"] = "edge extension";
  for (QString name : {"cover.pdf", "interior.pdf"}) {
    QFile f(stage.filePath(name));
    QCryptographicHash hash(QCryptographicHash::Sha256);
    require(f.open(QIODevice::ReadOnly) && hash.addData(&f), "Cannot hash PDF");
    report[name] = QString(hash.result().toHex());
  }
  QFile manifest(stage.filePath("job.json"));
  auto data = QJsonDocument(report).toJson();
  require(manifest.open(QIODevice::WriteOnly) &&
              manifest.write(data) == data.size() && manifest.flush(),
          "Manifest write failed");
  manifest.close();
  require(QDir().rename(stage.path(), dir), "Cannot publish job");
  stage.setAutoRemove(false);
}
