#pragma once
#include "production.h"

struct LabPreset {
  QString name;
  QString vendor;
  int widthUm = 0;
  int heightUm = 0;
  int marginUm = 0;
  Binding::Kind kind = Binding::Perfect;
  int caliperUm = 0;
  int blockUm = 0;
  int boardUm = 0;
  int hingeUm = 0;
  int wrapUm = 0;
  int bleedUm = 3000;
  QString summary() const {
    QString kindName = QStringList{"Perfect bound", "Case bound",
                                   "Layflat spreads", "Saddle stitch"}
                           .at(int(kind));
    return QString("%1  •  %2 × %3 mm  •  %4  •  Bleed %5 mm  •  Margin %6 mm")
        .arg(vendor)
        .arg(widthUm / 1000.0, 0, 'g', 5)
        .arg(heightUm / 1000.0, 0, 'g', 5)
        .arg(kindName)
        .arg(bleedUm / 1000.0, 0, 'g', 4)
        .arg(marginUm / 1000.0, 0, 'g', 4);
  }
};

inline const QList<LabPreset> &labPresets() {
  static const QList<LabPreset> presets = {
      {"Canvera — 12×12 in Layflat Flush Mount", "Canvera", 304800, 304800,
       10000, Binding::Layflat, 0, 12000, 2500, 6000, 15000, 3000},
      {"Canvera — 12×18 in (36×12 spread) Karizma Layflat", "Canvera", 457200,
       304800, 12000, Binding::Layflat, 0, 14000, 2500, 6000, 15000, 3000},
      {"Karizma — 12×18 in Layflat Album", "Karizma", 457200, 304800, 10000,
       Binding::Layflat, 0, 12000, 2500, 5000, 15000, 3000},
      {"Karizma — 10×15 in Layflat Album", "Karizma", 381000, 254000, 10000,
       Binding::Layflat, 0, 10000, 2500, 5000, 14000, 3000},
      {"Printo — A4 Landscape Hardcover", "Printo", 297000, 210000, 10000,
       Binding::Case, 170, 0, 2500, 7000, 16000, 3000},
      {"Printo — 8×8 in Softcover", "Printo", 203200, 203200, 8000,
       Binding::Perfect, 150, 0, 0, 0, 0, 3000},
      {"WHCC — 12×12 in Press Hardcover", "WHCC", 304800, 304800, 12700,
       Binding::Case, 180, 0, 2500, 6350, 15875, 3175},
      {"Miller's — 10×10 in Signature Layflat", "Miller's", 254000, 254000,
       12700, Binding::Layflat, 0, 12700, 2500, 6350, 15875, 3175},
      {"Pixellu / Zno — 12×12 in Flush Mount", "Pixellu / Zno", 304800, 304800,
       10000, Binding::Layflat, 0, 11000, 2500, 6000, 15000, 3000},
      {"Blurb — 10×8 in Hardcover", "Blurb", 254000, 203200, 9525,
       Binding::Case, 150, 0, 2500, 6350, 15875, 3175}};
  return presets;
}
