#include "proofing.h"
#include <QBuffer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace {
QString spreadLabel(int i, int total) {
  if (i == 0)
    return "Front cover";
  if (i == total - 1)
    return "Back cover";
  return QString("Pages %1 – %2").arg(2 * i).arg(2 * i + 1);
}

QString htmlEscape(QString s) {
  return s.replace('&', "&amp;")
      .replace('<', "&lt;")
      .replace('>', "&gt;")
      .replace('"', "&quot;");
}

QString safeScriptJson(const QByteArray &json) {
  QString out = QString::fromUtf8(json);
  out.replace("</", "<\\/");
  out.replace(QChar(0x2028), "\\u2028");
  out.replace(QChar(0x2029), "\\u2029");
  return out;
}
} // namespace

void exportClientProofHtml(const Book &book, const QString &htmlPath,
                           const QString &albumTitle, int longEdge,
                           std::function<bool(int, int)> progress) {
  const int count = book.sheets.size();
  require(count >= 1, "Album has no spreads to proof.");
  const int edge = qBound(400, longEdge, 2400);
  QJsonArray spreads;
  for (int i = 0; i < count; ++i) {
    require(!progress || progress(i, count), "Proof export cancelled.");
    const auto &s = book.sheets[i];
    const int w = book.span(i), h = book.height;
    QSize target = QSize(w, h).scaled(edge, edge, Qt::KeepAspectRatio);
    target = target.expandedTo(QSize(1, 1));
    QImage img(target, QImage::Format_RGB32);
    require(!img.isNull(), "Out of memory rendering proof spread.");
    img.fill(Qt::white);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.scale(double(target.width()) / w, double(target.height()) / h);
    book.draw(p, i, false);
    p.end();
    QByteArray jpg;
    QBuffer buf(&jpg);
    buf.open(QIODevice::WriteOnly);
    require(img.save(&buf, "JPEG", 86), "Failed to encode proof JPEG.");
    QJsonObject entry{
        {"index", i},
        {"id", s.id},
        {"label", spreadLabel(i, count)},
        {"title", s.title},
        {"image",
         "data:image/jpeg;base64," + QString::fromLatin1(jpg.toBase64())},
        {"status", s.review.status},
        {"comment", s.review.comment},
        {"author", s.review.author}};
    spreads.append(entry);
  }
  require(!progress || progress(count, count), "Proof export cancelled.");

  const QString titleText =
      albumTitle.trimmed().isEmpty() ? "Album Proof" : albumTitle.trimmed();
  const QJsonObject payload{{"format", "omega-client-review-v1"},
                            {"album", titleText},
                            {"spreads", spreads}};
  const QByteArray payloadJson =
      QJsonDocument(payload).toJson(QJsonDocument::Compact);

  const QString html = QString(R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>%1 — Client Proof</title>
<style>
  :root {
    --bg: #101d27; --panel: #172835; --line: #294052; --ink: #eef4f6;
    --muted: #98b0bf; --accent: #5cd6b8; --ok: #2ea87f; --warn: #e09f3e;
  }
  * { box-sizing: border-box; }
  body { margin: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
         background: var(--bg); color: var(--ink); display: flex; flex-direction: column; height: 100vh; }
  header { display: flex; align-items: center; gap: 12px; padding: 10px 18px;
           background: var(--panel); border-bottom: 1px solid var(--line); flex-wrap: wrap; }
  header .brand { color: var(--accent); font-weight: 800; letter-spacing: 1px; }
  header h1 { font-size: 16px; margin: 0; flex: 1; min-width: 180px; }
  input[type=text], textarea { background: #0f1c26; color: var(--ink); border: 1px solid var(--line);
                               border-radius: 6px; padding: 7px 10px; font: inherit; }
  input[type=text]:focus, textarea:focus { outline: none; border-color: var(--accent); }
  button { background: #203545; color: var(--ink); border: 1px solid var(--line); border-radius: 6px;
           padding: 7px 12px; font: inherit; cursor: pointer; }
  button:hover { border-color: var(--accent); }
  button.primary { background: #0f7662; border-color: #0f7662; color: #fff; font-weight: 600; }
  button.ok.active { background: var(--ok); border-color: var(--ok); color: #fff; }
  button.warn.active { background: var(--warn); border-color: var(--warn); color: #1a1408; font-weight: 600; }
  main { flex: 1; display: grid; grid-template-columns: 1fr 310px; min-height: 0; }
  @media (max-width: 900px) { main { grid-template-columns: 1fr; grid-template-rows: 1fr auto; } }
  .stage { position: relative; display: flex; align-items: center; justify-content: center;
           overflow: auto; padding: 18px; background: #0c1720; }
  .stage img { max-width: 100%; max-height: 100%; box-shadow: 0 18px 48px rgba(0,0,0,.55);
               border-radius: 3px; cursor: zoom-in; transition: transform .18s ease; }
  .stage img.zoomed { max-width: none; max-height: none; transform-origin: top left; cursor: zoom-out; }
  .nav { position: absolute; top: 50%; transform: translateY(-50%); background: rgba(16,29,39,.8);
         width: 40px; height: 48px; font-size: 20px; border-radius: 8px; }
  .nav.prev { left: 12px; } .nav.next { right: 12px; }
  aside { background: var(--panel); border-left: 1px solid var(--line); padding: 16px;
          display: flex; flex-direction: column; gap: 12px; overflow: auto; }
  .meta { font-size: 13px; color: var(--muted); }
  .row { display: flex; gap: 8px; }
  .row button { flex: 1; }
  textarea { width: 100%; min-height: 110px; resize: vertical; }
  .summary { font-size: 12px; color: var(--muted); padding-top: 4px; border-top: 1px solid var(--line); }
  footer { display: flex; gap: 8px; padding: 10px 14px; overflow-x: auto;
           background: var(--panel); border-top: 1px solid var(--line); }
  .thumb { position: relative; flex: 0 0 auto; border: 2px solid transparent; border-radius: 6px;
           padding: 3px; background: #0f1c26; cursor: pointer; text-align: center; }
  .thumb.active { border-color: var(--accent); }
  .thumb img { height: 54px; display: block; border-radius: 3px; }
  .thumb span { display: block; font-size: 10px; color: var(--muted); margin-top: 2px; max-width: 110px;
                overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
  .dot { position: absolute; top: 5px; right: 5px; width: 10px; height: 10px; border-radius: 50%;
         display: none; border: 1px solid #0c1720; }
  .dot.approved { display: block; background: var(--ok); }
  .dot.changes { display: block; background: var(--warn); }
</style>
</head>
<body>
<header>
  <span class="brand" style="display:inline-flex;align-items:center;gap:8px"><svg width="22" height="22" viewBox="0 0 256 256" xmlns="http://www.w3.org/2000/svg"><rect x="10" y="10" width="236" height="236" rx="52" fill="#0c594b" stroke="#e4bd6d" stroke-width="10"/><polygon points="42,102 84,94 124,102 124,196 84,190 42,196" fill="#fcf8ef"/><polygon points="132,102 172,94 214,102 214,196 172,190 132,196" fill="#f7f1e4"/><rect x="124" y="100" width="8" height="96" fill="#122a30"/><rect x="52" y="114" width="62" height="62" rx="4" fill="#1d6c61"/><rect x="142" y="114" width="62" height="34" rx="4" fill="#c05c4a"/><polygon points="122,196 134,196 134,224 128,217 122,224" fill="#e4bd6d"/></svg>PHOTOBOOK STUDIO</span>
  <h1 id="albumTitle"></h1>
  <input id="clientName" type="text" placeholder="Your name (optional)">
  <button id="exportBtn" class="primary">Download review notes (.json)</button>
</header>
<main>
  <div class="stage">
    <button class="nav prev" id="prevBtn" title="Previous (←)">‹</button>
    <img id="spreadImg" alt="Spread preview">
    <button class="nav next" id="nextBtn" title="Next (→)">›</button>
  </div>
  <aside>
    <div>
      <strong id="spreadLabel"></strong>
      <div class="meta" id="spreadMeta"></div>
    </div>
    <div class="row">
      <button id="approveBtn" class="ok">✓ Approve</button>
      <button id="changeBtn" class="warn">✎ Request changes</button>
    </div>
    <label for="commentBox" class="meta">Revision notes for this spread</label>
    <textarea id="commentBox" placeholder="Leave notes, swap requests, spelling fixes…"></textarea>
    <div class="meta">Click image to toggle 1× / 2× zoom. Use ← / → arrow keys to browse. Notes save automatically in your browser.</div>
    <div class="summary" id="summaryText"></div>
  </aside>
</main>
<footer id="thumbs"></footer>
<script>
const PROOF = %2;
const STORAGE_KEY = "omega-review:" + PROOF.album + ":" + PROOF.spreads.map(s => s.id).join(",").slice(0, 64);
let idx = 0;
let zoomed = false;
let state = { client: "", notes: {} };
for (const s of PROOF.spreads) {
  if (s.status || s.comment) state.notes[s.id] = { status: s.status || "", comment: s.comment || "" };
  if (s.author && !state.client) state.client = s.author;
}
try {
  const saved = JSON.parse(localStorage.getItem(STORAGE_KEY) || "null");
  if (saved && saved.notes) state = saved;
} catch (_) {}

const elTitle = document.getElementById("albumTitle");
const elClient = document.getElementById("clientName");
const elImg = document.getElementById("spreadImg");
const elLabel = document.getElementById("spreadLabel");
const elMeta = document.getElementById("spreadMeta");
const elApprove = document.getElementById("approveBtn");
const elChange = document.getElementById("changeBtn");
const elComment = document.getElementById("commentBox");
const elSummary = document.getElementById("summaryText");
const elThumbs = document.getElementById("thumbs");

elTitle.textContent = PROOF.album;
elClient.value = state.client || "";

function persist() {
  state.client = elClient.value.trim();
  try { localStorage.setItem(STORAGE_KEY, JSON.stringify(state)); } catch (_) {}
  updateSummary();
  updateDots();
}
function noteFor(s) {
  if (!state.notes[s.id]) state.notes[s.id] = { status: "", comment: "" };
  return state.notes[s.id];
}
function updateSummary() {
  let ok = 0, ch = 0, cm = 0;
  for (const s of PROOF.spreads) {
    const n = state.notes[s.id];
    if (!n) continue;
    if (n.status === "approved") ok++;
    if (n.status === "changes") ch++;
    if (n.comment && n.comment.trim()) cm++;
  }
  elSummary.textContent = `${PROOF.spreads.length} spreads • ${ok} approved • ${ch} changes requested • ${cm} notes`;
}
function updateDots() {
  const cards = elThumbs.querySelectorAll(".thumb");
  PROOF.spreads.forEach((s, i) => {
    const n = state.notes[s.id] || {};
    const dot = cards[i].querySelector(".dot");
    dot.className = "dot" + (n.status === "approved" ? " approved" : n.status === "changes" ? " changes" : "");
    cards[i].classList.toggle("active", i === idx);
  });
}
function show(i) {
  idx = Math.max(0, Math.min(PROOF.spreads.length - 1, i));
  const s = PROOF.spreads[idx];
  const n = noteFor(s);
  zoomed = false;
  elImg.classList.remove("zoomed");
  elImg.style.width = "";
  elImg.src = s.image;
  elLabel.textContent = s.label + (s.title ? " — " + s.title : "");
  elMeta.textContent = `Spread ${idx + 1} of ${PROOF.spreads.length}`;
  elApprove.classList.toggle("active", n.status === "approved");
  elChange.classList.toggle("active", n.status === "changes");
  elComment.value = n.comment || "";
  updateDots();
  updateSummary();
  const activeThumb = elThumbs.children[idx];
  if (activeThumb) activeThumb.scrollIntoView({ block: "nearest", inline: "center" });
}
PROOF.spreads.forEach((s, i) => {
  const div = document.createElement("div");
  div.className = "thumb";
  const im = document.createElement("img"); im.src = s.image; im.alt = s.label;
  const dot = document.createElement("div"); dot.className = "dot";
  const cap = document.createElement("span"); cap.textContent = s.label;
  div.append(im, dot, cap);
  div.onclick = () => show(i);
  elThumbs.appendChild(div);
});
elApprove.onclick = () => {
  const n = noteFor(PROOF.spreads[idx]);
  n.status = n.status === "approved" ? "" : "approved";
  persist(); show(idx);
};
elChange.onclick = () => {
  const n = noteFor(PROOF.spreads[idx]);
  n.status = n.status === "changes" ? "" : "changes";
  persist(); show(idx);
};
elComment.oninput = () => {
  noteFor(PROOF.spreads[idx]).comment = elComment.value;
  persist();
};
elClient.oninput = persist;
elImg.onclick = () => {
  zoomed = !zoomed;
  elImg.classList.toggle("zoomed", zoomed);
  elImg.style.width = zoomed ? (elImg.naturalWidth * 1.6) + "px" : "";
};
document.getElementById("prevBtn").onclick = () => show(idx - 1);
document.getElementById("nextBtn").onclick = () => show(idx + 1);
document.addEventListener("keydown", e => {
  if (e.target.tagName === "TEXTAREA" || e.target.tagName === "INPUT") return;
  if (e.key === "ArrowLeft") show(idx - 1);
  if (e.key === "ArrowRight") show(idx + 1);
});
document.getElementById("exportBtn").onclick = () => {
  const out = {
    format: "omega-client-review-v1",
    album: PROOF.album,
    client: elClient.value.trim(),
    exportedAt: new Date().toISOString(),
    spreads: PROOF.spreads.map(s => {
      const n = state.notes[s.id] || { status: "", comment: "" };
      return { index: s.index, id: s.id, label: s.label, status: n.status || "", comment: (n.comment || "").trim() };
    })
  };
  const blob = new Blob([JSON.stringify(out, null, 2)], { type: "application/json" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = PROOF.album.replace(/[^a-z0-9_-]+/gi, "_") + "-review.json";
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1000);
};
show(0);
</script>
</body>
</html>
)HTML")
                           .arg(htmlEscape(titleText),
                                safeScriptJson(payloadJson));

  QSaveFile out(htmlPath);
  const QByteArray bytes = html.toUtf8();
  require(out.open(QIODevice::WriteOnly) &&
              out.write(bytes) == bytes.size() && out.commit(),
          "Cannot write client proofing HTML.");
}

ReviewImportSummary importClientReviewJson(Book &book,
                                           const QString &jsonPath) {
  QFile file(jsonPath);
  require(file.open(QIODevice::ReadOnly) && file.size() <= 16 * 1024 * 1024,
          "Cannot read client review JSON.");
  QJsonParseError err;
  QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
  require(err.error == QJsonParseError::NoError && doc.isObject(),
          "Invalid client review JSON.");
  QJsonObject root = doc.object();
  require(root["format"].toString() == "omega-client-review-v1" &&
              root["spreads"].isArray(),
          "Unsupported client review file format.");
  const QString author = root["client"].toString().trimmed();
  QMap<QString, int> byId;
  for (int i = 0; i < book.sheets.size(); ++i)
    byId.insert(book.sheets[i].id, i);

  ReviewImportSummary summary;
  for (const auto &val : root["spreads"].toArray()) {
    if (!val.isObject())
      continue;
    const QJsonObject o = val.toObject();
    int target = -1;
    const QString id = o["id"].toString();
    if (!id.isEmpty() && byId.contains(id))
      target = byId.value(id);
    else if (o.contains("index")) {
      int idx = o["index"].toInt(-1);
      if (idx >= 0 && idx < book.sheets.size())
        target = idx;
    }
    if (target < 0)
      continue;
    QString status = o["status"].toString().trimmed().toLower();
    if (status != "approved" && status != "changes")
      status.clear();
    const QString comment = o["comment"].toString().trimmed();
    book.sheets[target].review = {
        status, comment,
        (!status.isEmpty() || !comment.isEmpty()) ? author : QString()};
    ++summary.matched;
    if (status == "approved")
      ++summary.approved;
    else if (status == "changes")
      ++summary.changes;
    if (!comment.isEmpty())
      ++summary.comments;
  }
  require(summary.matched > 0, "No spreads matched this album.");
  return summary;
}
