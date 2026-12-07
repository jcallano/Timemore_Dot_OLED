// ============================================================================
// PANTALLAS DEL POUR-OVER GUIADO (41_guia.ino)
//   Vista 0: el paso en curso (qué hacer, el peso y el siguiente giro). En Resumen, la ficha completa.
//   Vista 2: perfil en vivo, la misma gráfica del historial dibujándose mientras se prepara.
// Pantalla de 128x64; fuente de 6 px por carácter: 21 caracteres por línea.
// Pestaña del sketch: el IDE la concatena tras firmware.ino (orden alfabético).
// ============================================================================

static void fmtMinSec(uint32_t ms, char* out, size_t cap) {
  const uint32_t s = ms / 1000UL;
  snprintf(out, cap, "%lu:%02lu", (unsigned long)(s / 60UL), (unsigned long)(s % 60UL));
}

// Vertidos para la pantalla: "B+2" (bloom y 2 tandas) o "3V" / "3P"
static void guidePoursLabel(char* out, size_t cap) {
  const uint8_t live = pourSegmenter.livePours(currentWeightGrams);
  if (bloomEndMs > 0 && bloomWaterG >= 1.0f) {
    snprintf(out, cap, "B+%u", (unsigned)(live > poursAtBloomEnd ? live - poursAtBloomEnd : 0));
  } else {
    snprintf(out, cap, TR("%uV", "%uP"), (unsigned)live);
  }
}

// Texto con un trozo resaltado (en negativo): antes + resaltado + después, en una línea
static void drawTextHighlight(int x, int y, const char* before, const char* hl, bool on, const char* after) {
  oledDrawText(x, y, before, 1);
  x += static_cast<int>(strlen(before)) * 6;
  const int w = static_cast<int>(strlen(hl)) * 6;
  if (on) oledFillRect(x - 1, y - 1, w + 1, 8, true);   // filas y-1..y+6: no pisa las líneas vecinas
  oledDrawText(x, y, hl, 1, on);
  oledDrawText(x + w, y, after, 1);
}

// Barra de progreso hacia un objetivo (x 0..69) y etiqueta a la derecha (hasta 9 caracteres)
static void drawGuideBar(int y, float value, float target, const char* label) {
  oledDrawRect(0, y, 70, 7, true);
  if (target > 0.1f && value > 0.0f) {
    int w = static_cast<int>((value / target) * 66.0f + 0.5f);
    if (w > 66) w = 66;
    oledFillRect(2, y + 2, w, 3, true);
  }
  oledDrawText(74, y, label, 1);
}

// Medidor de caudal del barista: el número a la izquierda y una barra de 0 a 10 g/s con tres zonas:
// lento (< 3,5 g/s), zona ideal del pour-over (3,5-7,5 g/s, entre muescas y con puntos guía) y demasiado
// rápido (> 7,5 g/s, la barra pasa a rayada). Ocupa de y - 1 a y + 8.
void drawFlowGauge(int y, float gps) {
  float shown = fabsf(gps);
  if (shown > 15.0f) shown = 15.0f;
  char buf[10];
  if (shown < 10.0f) snprintf(buf, sizeof(buf), "%3.1fg/s", shown);
  else               snprintf(buf, sizeof(buf), "%2.0f.g/s", shown);
  oledDrawText(0, y, buf, 1);

  const int x0 = 38, gaugeW = 90, innerW = gaugeW - 4;   // zona útil desde x = 40
  const int markLo = x0 + 2 + (innerW * 35) / 100;       // 3.5 g/s
  const int markHi = x0 + 2 + (innerW * 75) / 100;       // 7.5 g/s
  oledDrawRect(x0, y, gaugeW, 8, true);
  for (int m = 0; m < 2; m++) {
    const int mx = (m == 0) ? markLo : markHi;
    oledDrawPixel(mx, y - 1, true);
    oledDrawPixel(mx, y + 1, true);
    oledDrawPixel(mx, y + 6, true);
    oledDrawPixel(mx, y + 8, true);
  }
  for (int gx = markLo + 4; gx <= markHi - 4; gx += 4) oledDrawPixel(gx, y + 3, true);

  const float barFlow = (shown > 10.0f) ? 10.0f : shown;
  int fillW = static_cast<int>((barFlow / 10.0f) * static_cast<float>(innerW) + 0.5f);
  if (fillW > innerW) fillW = innerW;
  const int solidMax = markHi - (x0 + 2);
  if (fillW > 0) {
    oledFillRect(x0 + 2, y + 2, (fillW <= solidMax) ? fillW : solidMax, 4, true);
    for (int px = solidMax; px < fillW; px++) {
      if ((px & 1) == 0) oledFillRect(x0 + 2 + px, y + 2, 1, 4, true);
    }
  }
}

// Gráfica de un pour-over (historial y perfil en vivo): caja de 128x42 desde y = 13, columnas desde x = 4,
// línea de peso (2 px) y barras punteadas de caudal, alturas 0..38 px.
// targetH: altura de la línea punteada del agua objetivo (-1 = sin ella). markX: columna del fin del bloom.
void drawPourCurves(const uint8_t* wc, const uint8_t* fc, uint8_t n, int targetH, int markX) {
  oledDrawRect(0, 13, 128, 42, true);
  if (targetH >= 0 && targetH <= 38) {
    for (int x = 4; x < 124; x += 3) oledDrawPixel(x, 53 - targetH, true);
  }
  if (markX >= 0 && markX < POUR_GRAPH_POINTS) {
    for (int y = 15; y < 54; y += 3) oledDrawPixel(4 + markX, y, true);
  }
  for (uint8_t x = 0; x < n && x < POUR_GRAPH_POINTS; x++) {
    const int px = 4 + x;
    uint8_t hF = fc[x];
    if (hF > 38) hF = 38;
    for (uint8_t y = 0; y < hF; y += 2) oledDrawPixel(px, 53 - y, true);

    uint8_t hW = wc[x];
    if (hW > 38) hW = 38;
    const int py = 53 - hW;
    oledDrawPixel(px, py, true);
    if (py > 14) oledDrawPixel(px, py - 1, true);
    if (x > 0) {
      uint8_t prev = wc[x - 1];
      if (prev > 38) prev = 38;
      const int prevPy = 53 - prev;
      const int yMin = (py < prevPy) ? py : prevPy;
      const int yMax = (py > prevPy) ? py : prevPy;
      for (int yy = yMin; yy <= yMax; yy++) oledDrawPixel(px, yy, true);
    }
  }
}

// ---------------------------------------------------------------------------
// Vista 2: perfil en vivo
// ---------------------------------------------------------------------------
// Escala: Y fija al agua objetivo de la receta (si se pasa, crece); X empieza en 3:00 y se estira x1.5
// de golpe cuando el café dura más (sin reescalar a cada segundo, para que la curva no tiemble).
void renderLiveProfileOled() {
  static uint8_t wc[POUR_GRAPH_POINTS], fc[POUR_GRAPH_POINTS];
  const uint32_t el = brewElapsedMs();
  const float target = targetWaterGrams();

  float maxW = 0.0f;
  for (uint16_t i = 0; i < liveSampleCount; i++) {
    if (psramLiveSamples[i].weightGrams > maxW) maxW = psramLiveSamples[i].weightGrams;
  }
  float yMax = (maxW > target ? maxW : target) * 1.05f;
  if (yMax < 10.0f) yMax = 10.0f;
  float windowS = 180.0f;
  while (el / 1000.0f > windowS) windowS *= 1.5f;

  uint8_t cols = 0;
  if (brewStartMs != 0 && liveSampleCount > 0) {
    cols = static_cast<uint8_t>(constrain(lroundf((el / 1000.0f) / windowS * POUR_GRAPH_POINTS), 1L,
                                          static_cast<long>(POUR_GRAPH_POINTS)));
    for (uint8_t x = 0; x < cols; x++) {
      uint32_t idx = static_cast<uint32_t>((x * windowS / POUR_GRAPH_POINTS) * 2.0f);   // muestras a 2 Hz
      if (idx >= liveSampleCount) idx = liveSampleCount - 1;
      const float w = psramLiveSamples[idx].weightGrams;
      const float f = psramLiveSamples[idx].flowGps;
      wc[x] = static_cast<uint8_t>(constrain(lroundf(w / yMax * 38.0f), 0L, 38L));
      fc[x] = static_cast<uint8_t>(constrain(lroundf(f / POUR_GRAPH_MAX_GPS * 38.0f), 0L, 38L));
    }
  }
  const int targetH = static_cast<int>(lroundf(target / yMax * 38.0f));
  const int markX = (bloomEndMs > 0) ? static_cast<int>((bloomEndMs / 1000.0f) / windowS * POUR_GRAPH_POINTS) : -1;

  // Cabecera: agua, ratio, vertidos y tiempo ("245G 1:16.3 B+2 2:14")
  oledFillRect(0, 0, 128, 11, true);
  const float water = guideWaterGrams();
  char pours[8], tm[10], hdr[28];
  guidePoursLabel(pours, sizeof(pours));
  fmtMinSec(el, tm, sizeof(tm));
  snprintf(hdr, sizeof(hdr), "%3.0fg 1:%4.1f %s %s", water,
           water / brewDoseGrams(), pours, tm);
  oledDrawText(2, 2, hdr, 1, true);

  drawPourCurves(wc, fc, cols, targetH, markX);
  if (cols == 0) {
    oledDrawText(10, 24, TR("EL PERFIL SALE", "THE PROFILE STARTS"), 1);
    oledDrawText(10, 34, TR("CON EL 1ER VERTIDO", "WITH THE 1ST POUR"), 1);
  }

  // Pie: caudal ahora, máximo y toques de la tetera descartados
  char foot[28];
  snprintf(foot, sizeof(foot), TR("F%.1f MAX%.1f TOQ%u", "F%.1f MAX%.1f TAP%u"),
           fabsf(displayedFlowRateGps), guidePeakGps, (unsigned)pourSegmenter.taps());
  oledDrawText(0, 56, foot, 1);
}

// ---------------------------------------------------------------------------
// Vista 0: resumen (último paso)
// ---------------------------------------------------------------------------
static void renderGuideSummaryOled() {
  const PourOverRecord* rec = findPourById(guidePourId);
  const uint32_t total = timerAccumulatedMs;
  char tm[10], line[28];

  oledFillRect(0, 0, 128, 11, true);
  if (guidePourId != 0) snprintf(line, sizeof(line), TR("RESUMEN #%u", "SUMMARY #%u"), guidePourId);
  else                  snprintf(line, sizeof(line), "%s", TR("SIN GUARDAR", "NOT SAVED"));
  oledDrawText(2, 2, line, 1, true);
  fmtMinSec(total, tm, sizeof(tm));
  oledDrawText(126 - static_cast<int>(strlen(tm)) * 6, 2, tm, 1, true);

  const float water = waterTotalG;
  const float dose  = rec ? rec->doseGrams : brewDoseGrams();
  snprintf(line, sizeof(line), TR("AGUA %.0fg 1:%.1f %uC", "WATER %.0fg 1:%.1f %uC"), water,
           dose > 0.1f ? water / dose : 0.0f, (unsigned)waterTempC);
  oledDrawText(2, 14, line, 1);

  char pours[8];
  guidePoursLabel(pours, sizeof(pours));
  bool measured = yieldMeasured;
  float bev = yieldGrams;
  if (!measured && rec != nullptr) bev = pourBeverageGrams(*rec, &measured);
  if (measured) snprintf(line, sizeof(line), "YIELD %.1fg  %s", bev, pours);
  else          snprintf(line, sizeof(line), TR("YIELD %.0fg* %s", "YIELD %.0fg* %s"), bev, pours);
  oledDrawText(2, 24, line, 1);

  char b[10], d[10];
  if (bloomEndMs > 0) fmtMinSec(bloomEndMs, b, sizeof(b)); else snprintf(b, sizeof(b), "--");
  if (pourEndMs > 0 && total >= pourEndMs) fmtMinSec(total - pourEndMs, d, sizeof(d)); else snprintf(d, sizeof(d), "--");
  snprintf(line, sizeof(line), "BLOOM %s  DD %s", b, d);
  oledDrawText(2, 34, line, 1);

  // Con la dosis pesada, la dosis y la retención del molino; si no, el caudal
  if (guideBeansG > 0.0f && guideGroundG > 0.0f)
    snprintf(line, sizeof(line), TR("DOSIS %.1fg RET %+.1fg", "DOSE %.1fg RET %+.1fg"), guideGroundG, fabsf(guideBeansG - guideGroundG) < 0.05f ? 0.0f : guideBeansG - guideGroundG);
  else if (guideDoseG > 0.0f)
    snprintf(line, sizeof(line), TR("DOSIS %.1fg (%s)", "DOSE %.1fg (%s)"), guideDoseG,
             guideGroundG > 0.0f ? TR("MOLIDO", "GROUND") : TR("GRANOS", "BEANS"));
  else
    snprintf(line, sizeof(line), TR("CAUDAL %.1f MAX %.1f", "FLOW %.1f MAX %.1f"),
             rec ? rec->avgFlowGps : 0.0f, rec ? rec->peakFlowGps : 0.0f);
  oledDrawText(2, 44, line, 1);

  oledDrawHLine(0, 53, 128, true);
  oledDrawText(2, 56, (guidePourId != 0 && r2Paired()) ? TR("GIRA > MEDIR TDS", "TURN > MEASURE TDS")
                                                       : TR("GIRA > OTRO CAFE", "TURN > NEXT BREW"), 1);
}

// ---------------------------------------------------------------------------
// Vista 0: el paso en curso
// ---------------------------------------------------------------------------
//   [VERTIDOS       1:42]   paso y cronómetro (antes de empezar: número de paso)
//     132.4 g               peso
//   4.1g/s [####:###  ]     línea A: caudal con el medidor de 3 zonas (o un dato)
//   [######    ] -118 B+2   línea B: barra hacia el agua objetivo (o un dato)
//   AL ACABAR GIRA >        línea C: qué hace el siguiente giro
void renderGuideOled() {
  if (guideStep == GuideStep::Summary) {
    renderGuideSummaryOled();
    return;
  }
  char buf[28], tm[10];

  // Barra superior
  if (brewStartMs != 0) fmtMinSec(brewElapsedMs(), tm, sizeof(tm));
  else                  snprintf(tm, sizeof(tm), "%u/10", static_cast<unsigned>(guideStepNumber(guideStep)));
  drawGuideTopBar(guideStepName(guideStep), tm, brewStartMs == 0);

  // Peso: en Yield, con el V60 fuera, la bebida (bruto - server); una vez medida, la medida
  float w = currentWeightGrams;
  if (guideStep == GuideStep::Yield && yieldMeasured)       w = yieldGrams;
  else if (guideStep == GuideStep::Yield && guideV60Removed()) w = rawWeightGrams - serverRawGrams;
  if (fabsf(w) < 0.05f) w = 0.0f;
  snprintf(buf, sizeof(buf), "%5.1f", w);
  if (guideStep == GuideStep::Ready) {
    // En Listo manda la receta: el peso, más pequeño
    oledDrawText(4, 14, buf, 2);
    oledDrawText(66, 21, "g", 1);
  } else {
    oledDrawText(4, 14, buf, 3);
    oledDrawText(110, 21, "g", 2);
  }

  const char* a = nullptr;
  const char* c = nullptr;
  char lineA[28] = "", lineB[28] = "";
  const float target = targetWaterGrams();

  switch (guideStep) {
    case GuideStep::Ready: {
      // Receta: dosis y ratio (agua objetivo), bloom, molienda y temperatura del agua; con 1 clic se
      // edita, el campo activo en negativo
      char dose[10], ratio[10], water[12], bloom[10], bloomG[12], grind[10], temp[8];
      snprintf(dose, sizeof(dose), "%.1fg", coffeeDoseGrams);
      snprintf(ratio, sizeof(ratio), "1:%.1f", pourRatio);
      snprintf(water, sizeof(water), " >%.0fg", target);
      snprintf(bloom, sizeof(bloom), "X%.1f", bloomFactor);
      snprintf(bloomG, sizeof(bloomG), " >%.0fg", bloomTargetGrams());
      snprintf(grind, sizeof(grind), "%.1f", grindPour);
      snprintf(temp, sizeof(temp), "%uC", (unsigned)waterTempC);
      drawTextHighlight(0, 31, "", dose, guideRecipeField == 0, " ");
      drawTextHighlight(6 * (static_cast<int>(strlen(dose)) + 1), 31, "", ratio, guideRecipeField == 1, water);
      drawTextHighlight(0, 39, "BLOOM ", bloom, guideRecipeField == 2, bloomG);
      const char* gl = TR("MOLIENDA ", "GRIND ");
      drawTextHighlight(0, 47, gl, grind, guideRecipeField == 3, "  ");
      drawTextHighlight(6 * static_cast<int>(strlen(gl) + strlen(grind) + 2), 47, "", temp, guideRecipeField == 4, "");
      c = guideRecipeEditing() ? TR("GIRA:AJUSTA CLIC:SIG", "TURN:ADJUST CLICK:NXT")
                               : TR("CLIC:RECETA  GIRA >", "CLICK:RECIPE TURN >");
      break;
    }
    case GuideStep::Cup:
    case GuideStep::Beans:
    case GuideStep::Server:
    case GuideStep::Dripper:
    case GuideStep::Ground: {
      // Pasos de pesar: línea A = qué poner (o un aviso), línea B = un dato o la barra, pie = controles
      const float net = currentWeightGrams;
      float ret = 0.0f;
      switch (guideStep) {
        case GuideStep::Cup:
          a = TR("PON EL VASO VACIO", "PUT THE EMPTY CUP");
          break;
        case GuideStep::Beans: {
          if (grinderRetentionAvg(&ret)) snprintf(lineA, sizeof(lineA), TR("RETENCION MEDIA %+.1fg", "AVG RETENTION %+.1fg"), ret);
          else                           a = TR("ECHA LOS GRANOS", "ADD THE BEANS");
          const float bt = beansTargetGrams();
          snprintf(buf, sizeof(buf), "%.1fg", bt);
          drawGuideBar(48, net, bt, buf);
          break;
        }
        case GuideStep::Server:
          a = TR("PON EL SERVER VACIO", "PUT THE EMPTY SERVER");
          if (guideBeansG > 0.0f) snprintf(lineB, sizeof(lineB), TR("GRANOS %.1fg", "BEANS %.1fg"), guideBeansG);
          break;
        case GuideStep::Dripper:
          a = TR("PON EL V60 MOJADO", "PUT THE RINSED V60");
          snprintf(lineB, sizeof(lineB), "%.1fg 1:%.1f > %.0fg", brewDoseGrams(), pourRatio, target);
          break;
        case GuideStep::Ground: {
          if (guideBeansG > 0.0f && net >= 1.0f)
            snprintf(lineA, sizeof(lineA), TR("GRANOS %.1f RET %+.1f", "BEANS %.1f RET %+.1f"), guideBeansG, fabsf(guideBeansG - net) < 0.05f ? 0.0f : guideBeansG - net);
          else
            a = TR("ECHA EL CAFE MOLIDO", "ADD THE GROUND COFFEE");
          const float dt = guideBeansG > 0.0f ? guideBeansG : coffeeDoseGrams;
          snprintf(buf, sizeof(buf), "%.1fg", dt);
          drawGuideBar(48, net, dt, buf);
          break;
        }
        default: break;
      }
      // Avisos (tienen prioridad sobre la instrucción)
      if (guidePendingAdvance) {
        a = guideStableForMs() >= 300 ? TR("GUARDANDO...", "SAVING...") : TR("ESPERA PESO QUIETO...", "HOLD STILL...");
      } else if (guideNotice == 1) {
        a = TR("CAFE GUARDADO: GIRA >", "COFFEE KEPT: TURN >");
      } else if (guideNotice == 5) {
        a = TR("CAFE PUESTO: GIRA >", "COFFEE IN: TURN >");
      } else if (guideNotice == 2) {
        a = (guideStep == GuideStep::Server) ? TR("FALTA EL SERVER", "NO SERVER ON SCALE")
                                             : TR("FALTA EL V60", "NO V60 ON SCALE");
      } else if (guideNotice == 3 || (guideStep == GuideStep::Server && guideServerNeedsClear)) {
        a = TR("QUITA EL VASO", "REMOVE THE CUP");
      } else if (net < -2.0f) {
        // Se quitó algo que estaba al tarar (la báscula no estaba vacía): se arregla con una tara
        a = TR("NEGATIVO: CLIC = TARA", "NEGATIVE: CLICK=TARE");
      }
      c = TR("CLIC:TARA GIRA:GUARDA", "CLICK:TARE TURN:SAVE");
      break;
    }
    case GuideStep::Bloom: {
      // Caudal mientras se vierte; en la espera del bloom, el tiempo de espera
      if (brewStartMs == 0) {
        a = TR("VIERTE EL BLOOM", "POUR THE BLOOM");
      } else if (!pourSegmenter.active() && pourSegmenter.lastPourEndMs() != 0) {
        fmtMinSec(millis() - pourSegmenter.lastPourEndMs(), tm, sizeof(tm));
        snprintf(lineA, sizeof(lineA), TR("ESPERA %s", "WAIT %s"), tm);
      } else {
        drawFlowGauge(39, displayedFlowRateGps);
      }
      snprintf(buf, sizeof(buf), "%.0fg", bloomTargetGrams());
      drawGuideBar(48, currentWeightGrams, bloomTargetGrams(), buf);
      c = TR("GIRA > VERTIDOS", "TURN > BREW");
      if (guideNotice == 4) c = TR("2 CLICS: REINICIAR", "2 CLICKS: RESTART");
      break;
    }
    case GuideStep::Brew: {
      drawFlowGauge(39, displayedFlowRateGps);
      const float left = target - currentWeightGrams;
      char pours[8];
      guidePoursLabel(pours, sizeof(pours));
      if (left >= 0.5f) snprintf(buf, sizeof(buf), "-%.0f %s", left, pours);
      else              snprintf(buf, sizeof(buf), "+%.0f %s", -left, pours);
      drawGuideBar(48, currentWeightGrams, target, buf);
      c = TR("AL ACABAR GIRA >", "DONE POURING TURN >");
      break;
    }
    case GuideStep::Drawdown:
      snprintf(lineA, sizeof(lineA), TR("AGUA %.1fg 1:%.1f", "WATER %.1fg 1:%.1f"), waterTotalG,
               waterTotalG / brewDoseGrams());
      if (brewStartMs != 0 && pourEndMs != 0) {
        fmtMinSec(brewElapsedMs() - pourEndMs, tm, sizeof(tm));
        snprintf(lineB, sizeof(lineB), "DRAWDOWN %s", tm);
      }
      c = TR("AL GOTEAR GIRA >", "DRIPPED? TURN >");
      break;
    case GuideStep::Yield:
      if (brewStartMs == 0)      a = TR("NO HUBO VERTIDO", "NO WATER POURED");
      else if (!yieldMeasured)   a = TR("QUITA EL V60", "REMOVE THE V60");
      else                       a = TR("YIELD MEDIDO", "YIELD MEASURED");
      if (guidePourId != 0) snprintf(lineB, sizeof(lineB), TR("GUARDADO #%u", "SAVED #%u"), guidePourId);
      c = TR("GIRA > RESUMEN", "TURN > SUMMARY");
      break;
    case GuideStep::Summary:
      break;
  }

  if (a != nullptr) oledDrawText(0, 40, a, 1);
  else if (lineA[0]) oledDrawText(0, 40, lineA, 1);
  if (lineB[0]) oledDrawText(0, 48, lineB, 1);
  if (c != nullptr) {
    oledDrawHLine(0, 55, 128, true);
    oledDrawText(0, 57, c, 1);
  }
}

// ============================================================================
// ESPRESSO GUIADO (48_guia_espresso.ino): receta, pasos de pesar, puck y resumen. El paso Shot usa la
// vista del shot de siempre (80_pantalla.ino).
// ============================================================================
static void renderEspGuideSummaryOled() {
  const ShotRecord* r = nullptr;
  for (uint8_t i = 0; i < savedShotsCount; i++) if (savedShots[i].shotId == espgShotId) r = &savedShots[i];
  char line[28];
  oledFillRect(0, 0, 128, 11, true);
  if (r) snprintf(line, sizeof(line), TR("RESUMEN #%u", "SUMMARY #%u"), espgShotId);
  else   snprintf(line, sizeof(line), "%s", TR("SIN GUARDAR", "NOT SAVED"));
  oledDrawText(2, 2, line, 1, true);
  if (!r) {
    oledDrawText(0, 24, TR("SHOT DESCARTADO", "SHOT DISCARDED"), 1);
  } else {
    snprintf(line, sizeof(line), "%.1fS", r->timeDs / 10.0f);
    oledDrawText(126 - static_cast<int>(strlen(line)) * 6, 2, line, 1, true);
    snprintf(line, sizeof(line), TR("BEBIDA %.1fg 1:%.2f", "YIELD %.1fg 1:%.2f"), r->yieldGrams,
             r->doseGrams > 0.1f ? r->yieldGrams / r->doseGrams : 0.0f);
    oledDrawText(2, 14, line, 1);
    if (espgBeansG > 0.0f && espgGroundG > 0.0f)
      snprintf(line, sizeof(line), TR("DOSIS %.1fg RET %+.1fg", "DOSE %.1fg RET %+.1fg"), r->doseGrams,
               fabsf(espgBeansG - espgGroundG) < 0.05f ? 0.0f : espgBeansG - espgGroundG);
    else
      snprintf(line, sizeof(line), TR("DOSIS %.1fg%s", "DOSE %.1fg%s"), r->doseGrams,
               espgDoseGrams() > 0.1f ? "" : TR(" (RECETA)", " (RECIPE)"));
    oledDrawText(2, 24, line, 1);
    if (r->flags & SHOT_FLAG_PI_KNOWN) snprintf(line, sizeof(line), "PI %.1fS  OBJ %.0fg %uS", r->piDs / 10.0f, r->targetGrams, r->targetSec);
    else                               snprintf(line, sizeof(line), TR("OBJETIVO %.0fg %uS", "TARGET %.0fg %uS"), r->targetGrams, r->targetSec);
    oledDrawText(2, 34, line, 1);
    snprintf(line, sizeof(line), TR("GOTEO %+.1fg %s", "DRIP %+.1fg %s"), r->yieldGrams - r->weightAtStop,
             (r->flags & SHOT_FLAG_AUTOSTOP) ? TR("FIN SOLO", "AUTO END") : TR("CORTE", "CUT"));
    oledDrawText(2, 44, line, 1);
  }
  oledDrawHLine(0, 53, 128, true);
  oledDrawText(2, 56, (r && r2Paired()) ? TR("GIRA > MEDIR TDS", "TURN > MEASURE TDS")
                                        : TR("GIRA > OTRO SHOT", "TURN > NEXT SHOT"), 1);
}

// AeroPress: resumen
static void renderAeroSummaryOled() {
  const PourOverRecord* rec = findPourById(aeroPourId);
  char line[28], tm[10], t2[10];
  oledFillRect(0, 0, 128, 11, true);
  if (aeroPourId != 0) snprintf(line, sizeof(line), TR("RESUMEN A%u", "SUMMARY A%u"), aeroPourId);
  else                 snprintf(line, sizeof(line), "%s", TR("SIN GUARDAR", "NOT SAVED"));
  oledDrawText(2, 2, line, 1, true);
  fmtMinSec(timerAccumulatedMs, tm, sizeof(tm));
  oledDrawText(126 - static_cast<int>(strlen(tm)) * 6, 2, tm, 1, true);
  const float dose = rec ? rec->doseGrams : aeroDoseNow();
  snprintf(line, sizeof(line), TR("AGUA %.0fg 1:%.1f %uC", "WATER %.0fg 1:%.1f %uC"), aeroWaterG,
           dose > 0.1f ? aeroWaterG / dose : 0.0f, (unsigned)aeroTempC);
  oledDrawText(2, 14, line, 1);
  bool measured = aeroYieldMeasured;
  float bev = aeroYieldG;
  if (!measured && rec != nullptr) bev = pourBeverageGrams(*rec, &measured);
  snprintf(line, sizeof(line), measured ? TR("BEBIDA %.1fg", "BEVERAGE %.1fg") : TR("BEBIDA %.0fg*", "BEVERAGE %.0fg*"), bev);
  oledDrawText(2, 24, line, 1);
  fmtMinSec(aeroSteepEndMs, tm, sizeof(tm));
  fmtMinSec(timerAccumulatedMs > aeroSteepEndMs ? timerAccumulatedMs - aeroSteepEndMs : 0, t2, sizeof(t2));
  snprintf(line, sizeof(line), TR("INF %s PRENSA %s", "STEEP %s PRESS %s"), tm, t2);
  oledDrawText(2, 34, line, 1);
  if (espgBeansG > 0.0f && espgGroundG > 0.0f)
    snprintf(line, sizeof(line), TR("DOSIS %.1fg RET %+.1fg", "DOSE %.1fg RET %+.1fg"), dose,
             fabsf(espgBeansG - espgGroundG) < 0.05f ? 0.0f : espgBeansG - espgGroundG);
  else
    snprintf(line, sizeof(line), TR("DOSIS %.1fg %s", "DOSE %.1fg %s"), dose,
             aeroInverted ? TR("INVERTIDA", "INVERTED") : TR("NORMAL", "UPRIGHT"));
  oledDrawText(2, 44, line, 1);
  oledDrawHLine(0, 53, 128, true);
  oledDrawText(2, 56, (aeroPourId != 0 && r2Paired()) ? TR("GIRA > MEDIR TDS", "TURN > MEASURE TDS")
                                                      : TR("GIRA > OTRO CAFE", "TURN > NEXT BREW"), 1);
}

// AeroPress: agua, infusión, prensado y bebida
static void renderAeroBrewOled() {
  char buf[28], tm[10];
  if (aeroStartMs != 0) fmtMinSec(aeroElapsedMs(), tm, sizeof(tm));
  else                  snprintf(tm, sizeof(tm), "%u/%u", espgStepNumber(espStep), espgStepTotal());
  drawGuideTopBar(espgStepName(espStep), tm, aeroStartMs == 0);

  const char* a = nullptr;
  const char* c = nullptr;
  char lineA[28] = "", lineB[28] = "";
  const uint32_t el = aeroElapsedMs();
  const uint32_t steepMs = aeroSteepSec * 1000UL;

  switch (espStep) {
    case EspStep::AeroWater: {
      float w = currentWeightGrams;
      if (fabsf(w) < 0.05f) w = 0.0f;
      snprintf(buf, sizeof(buf), "%5.1f", w);
      oledDrawText(4, 14, buf, 3);
      oledDrawText(110, 21, "g", 2);
      const float target = aeroTargetWaterG();
      if (aeroStartMs == 0) a = TR("VIERTE EL AGUA", "POUR THE WATER");
      else                  drawFlowGauge(39, displayedFlowRateGps);
      const float left = target - currentWeightGrams;
      if (left >= 0.5f) snprintf(buf, sizeof(buf), "-%.0fg", left);
      else              snprintf(buf, sizeof(buf), "+%.0fg", -left);
      drawGuideBar(48, currentWeightGrams, target, buf);
      if (espgNotice == 8)      a = TR("AUN NO HAY AGUA", "NO WATER YET");
      else if (espgNotice == 9) a = TR("YA HAY AGUA: GIRA >", "WATER IN: TURN >");
      c = TR("AL ACABAR GIRA >", "DONE POURING TURN >");
      break;
    }
    case EspStep::AeroSteep: {
      // Cuenta atrás grande hasta prensar
      const bool done = el >= steepMs;
      fmtMinSec(done ? el - steepMs : steepMs - el, tm, sizeof(tm));
      snprintf(buf, sizeof(buf), "%s%s", done ? "+" : "", tm);
      oledDrawText(4, 14, buf, 3);
      snprintf(lineA, sizeof(lineA), TR("AGUA %.0fg 1:%.1f", "WATER %.0fg 1:%.1f"), aeroWaterG,
               aeroWaterG / aeroDoseNow());
      if (done) {
        a = TR("A PRENSAR!", "PRESS NOW!");
        if (aeroInverted) snprintf(lineB, sizeof(lineB), "%s", TR("DALE LA VUELTA", "FLIP IT"));
      }
      c = TR("AL PRENSAR GIRA >", "PRESSING? TURN >");
      break;
    }
    case EspStep::AeroPlunge: {
      fmtMinSec(el > aeroSteepEndMs ? el - aeroSteepEndMs : 0, tm, sizeof(tm));
      oledDrawText(4, 14, tm, 3);
      a = TR("PRENSA DESPACIO", "PRESS SLOWLY");
      fmtMinSec(aeroSteepEndMs, buf, sizeof(buf));
      snprintf(lineB, sizeof(lineB), TR("INFUSION %s", "STEEP %s"), buf);
      c = TR("AL SISEAR GIRA >", "AT THE HISS TURN >");
      break;
    }
    case EspStep::AeroYield: {
      float w = aeroYieldMeasured ? aeroYieldG : rawWeightGrams - aeroCupRaw;
      if (fabsf(w) < 0.05f) w = 0.0f;
      snprintf(buf, sizeof(buf), "%5.1f", w);
      oledDrawText(4, 14, buf, 3);
      oledDrawText(110, 21, "g", 2);
      if (aeroYieldMeasured)  a = TR("BEBIDA MEDIDA", "BEVERAGE MEASURED");
      else if (aeroInverted)  a = TR("PON LA TAZA SOLA", "PUT THE CUP ALONE");
      else                    a = TR("QUITA LA AEROPRESS", "REMOVE THE AEROPRESS");
      if (aeroPourId != 0) snprintf(lineB, sizeof(lineB), TR("GUARDADA A%u", "SAVED A%u"), aeroPourId);
      c = TR("GIRA > RESUMEN", "TURN > SUMMARY");
      break;
    }
    default: break;
  }
  if (a != nullptr) oledDrawText(0, 40, a, 1);
  else if (lineA[0]) oledDrawText(0, 40, lineA, 1);
  if (lineB[0]) oledDrawText(0, 48, lineB, 1);
  if (c != nullptr) {
    oledDrawHLine(0, 55, 128, true);
    oledDrawText(0, 57, c, 1);
  }
}

void renderEspGuideOled() {
  if (espStep == EspStep::Summary)     { renderEspGuideSummaryOled(); return; }
  if (espStep == EspStep::AeroSummary) { renderAeroSummaryOled(); return; }
  if (espStep == EspStep::AeroWater || espStep == EspStep::AeroSteep || espStep == EspStep::AeroPlunge ||
      espStep == EspStep::AeroYield) {
    renderAeroBrewOled();
    return;
  }
  char buf[28], tm[10];
  snprintf(tm, sizeof(tm), "%u/%u", static_cast<unsigned>(espgStepNumber(espStep)), static_cast<unsigned>(espgStepTotal()));
  drawGuideTopBar(espgStepName(espStep), tm, true);

  const char* a = nullptr;
  const char* c = nullptr;
  char lineA[28] = "", lineB[28] = "";

  if (espStep == EspStep::Puck) {
    // Sin peso: el café está en el portafiltro y la báscula se lleva a la cafetera
    oledDrawText(0, 13, TR("WDT, TAMPER Y", "WDT, TAMP AND LOCK"), 1);
    oledDrawText(0, 21, TR("PORTAFILTRO PUESTO.", "THE PORTAFILTER."), 1);
    oledDrawText(0, 29, TR("BASCULA BAJO EL GRUPO", "SCALE UNDER THE GROUP"), 1);
    const float d = espgDoseGrams() > 0.1f ? espgDoseGrams() : espDoseGrams;
    if (espgNotice == 6) a = TR("SIN VUELTA ATRAS", "NO GOING BACK");
    else if (espgBeansG > 0.0f && espgGroundG > 0.0f)
      snprintf(lineA, sizeof(lineA), TR("DOSIS %.1fg RET %+.1f", "DOSE %.1fg RET %+.1f"), d,
               fabsf(espgBeansG - espgGroundG) < 0.05f ? 0.0f : espgBeansG - espgGroundG);
    else snprintf(lineA, sizeof(lineA), TR("DOSIS %.1fg", "DOSE %.1fg"), d);
    snprintf(lineB, sizeof(lineB), "%.1f > %.1fg  %uS", d, d * espRatio, espTargetSec);
    c = TR("LISTO? GIRA > TAZA", "READY? TURN > CUP");
  } else {
    float w = currentWeightGrams;
    if (fabsf(w) < 0.05f) w = 0.0f;
    snprintf(buf, sizeof(buf), "%5.1f", w);
    if (espStep == EspStep::Recipe && espgIsAero()) {
      // AeroPress: dosis y ratio (agua), infusión y temperatura, molienda y método
      oledDrawText(4, 14, buf, 2);
      oledDrawText(66, 21, "g", 1);
      char dose[10], ratio[10], out[12], steep[10], temp[8], grind[10];
      snprintf(dose, sizeof(dose), "%.1fg", aeroDoseGrams);
      snprintf(ratio, sizeof(ratio), "1:%.1f", aeroRatio);
      snprintf(out, sizeof(out), " >%.0fg", aeroDoseGrams * aeroRatio);
      fmtMinSec(aeroSteepSec * 1000UL, steep, sizeof(steep));
      snprintf(temp, sizeof(temp), "%uC", (unsigned)aeroTempC);
      snprintf(grind, sizeof(grind), "%.1f", grindAero);
      const char* inv = aeroInverted ? TR("INVERT", "INVERT") : TR("NORMAL", "UPRIGHT");
      drawTextHighlight(0, 31, "", dose, espgRecipeField == 0, " ");
      drawTextHighlight(6 * (static_cast<int>(strlen(dose)) + 1), 31, "", ratio, espgRecipeField == 1, out);
      const char* il = TR("INFUSION ", "STEEP ");
      drawTextHighlight(0, 39, il, steep, espgRecipeField == 2, "  ");
      drawTextHighlight(6 * static_cast<int>(strlen(il) + strlen(steep) + 2), 39, "", temp, espgRecipeField == 3, "");
      const char* gl = TR("MOLIENDA ", "GRIND ");
      drawTextHighlight(0, 47, gl, grind, espgRecipeField == 4, " ");
      drawTextHighlight(6 * static_cast<int>(strlen(gl) + strlen(grind) + 1), 47, "", inv, espgRecipeField == 5, "");
      c = espgRecipeEditing() ? TR("GIRA:AJUSTA CLIC:SIG", "TURN:ADJUST CLICK:NXT")
                              : TR("CLIC:RECETA  GIRA >", "CLICK:RECIPE TURN >");
    } else if (espStep == EspStep::Recipe) {
      oledDrawText(4, 14, buf, 2);
      oledDrawText(66, 21, "g", 1);
      char dose[10], ratio[10], tsec[8], grind[10], out[12];
      snprintf(dose, sizeof(dose), "%.1fg", espDoseGrams);
      snprintf(ratio, sizeof(ratio), "1:%.1f", espRatio);
      snprintf(out, sizeof(out), " >%.1fg", espDoseGrams * espRatio);
      snprintf(tsec, sizeof(tsec), "%uS", espTargetSec);
      snprintf(grind, sizeof(grind), "%.1f", grindEsp);
      drawTextHighlight(0, 31, "", dose, espgRecipeField == 0, " ");
      drawTextHighlight(6 * (static_cast<int>(strlen(dose)) + 1), 31, "", ratio, espgRecipeField == 1, out);
      drawTextHighlight(0, 39, TR("TIEMPO ", "TIME "), tsec, espgRecipeField == 2, "");
      drawTextHighlight(0, 47, TR("MOLIENDA ", "GRIND "), grind, espgRecipeField == 3, "");
      c = espgRecipeEditing() ? TR("GIRA:AJUSTA CLIC:SIG", "TURN:ADJUST CLICK:NXT")
                              : TR("CLIC:RECETA  GIRA >", "CLICK:RECIPE TURN >");
    } else {
      oledDrawText(4, 14, buf, 3);
      oledDrawText(110, 21, "g", 2);
      const float net = currentWeightGrams;
      float ret = 0.0f;
      switch (espStep) {
        case EspStep::DoserCup:
          a = TR("PON EL DOSIFICADOR", "PUT THE DOSING CUP");
          if (espgKnownDoser > 0.0f) snprintf(lineB, sizeof(lineB), TR("EL DE SIEMPRE %.1fg", "USUAL ONE %.1fg"), espgKnownDoser);
          break;
        case EspStep::Beans: {
          if (espgRetentionAvg(&ret)) snprintf(lineA, sizeof(lineA), TR("RETENCION MEDIA %+.1fg", "AVG RETENTION %+.1fg"), ret);
          else                        a = TR("ECHA LOS GRANOS", "ADD THE BEANS");
          const float bt = espgBeansTargetGrams();
          snprintf(buf, sizeof(buf), "%.1fg", bt);
          drawGuideBar(48, net, bt, buf);
          break;
        }
        case EspStep::GrinderCup:
          a = TR("PON VASO MOLINO VACIO", "PUT EMPTY GRINDER CUP");
          if (espgKnownGrinder > 0.0f) snprintf(lineB, sizeof(lineB), TR("EL DE SIEMPRE %.1fg", "USUAL ONE %.1fg"), espgKnownGrinder);
          break;
        case EspStep::Ground: {
          if (espgBeansG > 0.0f && net >= 1.0f)
            snprintf(lineA, sizeof(lineA), TR("GRANOS %.1f RET %+.1f", "BEANS %.1f RET %+.1f"), espgBeansG,
                     fabsf(espgBeansG - net) < 0.05f ? 0.0f : espgBeansG - net);
          else
            a = TR("MUELE EN EL VASO", "GRIND INTO THE CUP");
          const float dt = espgBeansG > 0.0f ? espgBeansG : espgRecipeDose();
          snprintf(buf, sizeof(buf), "%.1fg", dt);
          drawGuideBar(48, net, dt, buf);
          break;
        }
        case EspStep::Cup:
          a = TR("PON LA TAZA", "PUT THE CUP");
          if (espgKnownCup > 0.0f) snprintf(lineB, sizeof(lineB), TR("LA DE SIEMPRE %.1fg", "USUAL ONE %.1fg"), espgKnownCup);
          break;
        case EspStep::AeroCup:
          // La taza en la que se va a beber, sola: la AeroPress va en el paso siguiente
          a = TR("TAZA DE BEBER, VACIA", "YOUR EMPTY MUG");
          if (espgKnownCupA > 0.0f) snprintf(lineB, sizeof(lineB), TR("SIN AEROPRESS %.1fg", "NO AEROPRESS %.1fg"), espgKnownCupA);
          else                      snprintf(lineB, sizeof(lineB), "%s", TR("SOLA, SIN AEROPRESS", "MUG ONLY, NO AERO"));
          break;
        case EspStep::AeroBrewer:
          if (aeroInverted) {
            a = TR("AEROPRESS INVERTIDA", "INVERTED AEROPRESS");
            snprintf(lineB, sizeof(lineB), "%s", TR("CON CAFE, SIN TAZA", "COFFEE IN, NO MUG"));
          } else {
            a = TR("AEROPRESS SOBRE TAZA", "AEROPRESS ON THE MUG");
            snprintf(lineB, sizeof(lineB), "%s", TR("CON CAFE, SIN AGUA", "COFFEE IN, NO WATER"));
          }
          break;
        default: break;
      }
      // Avisos (prioridad sobre la instrucción)
      if (espgPending) {
        a = guideStableForMs() >= 300 ? TR("GUARDANDO...", "SAVING...") : TR("ESPERA PESO QUIETO...", "HOLD STILL...");
      } else if (espgWarn == 10) {
        a = TR("OTRO VASO? GIRA = SI", "OTHER CUP? TURN = YES");
      } else if (espgWarn == 11) {
        a = TR("DOSIS RARA? GIRA = SI", "ODD DOSE? TURN = YES");
      } else if (espgWarn == 12) {
        a = TR("OTRA TAZA? GIRA = SI", "OTHER CUP? TURN = YES");
      } else if (espgNotice == 1) {
        a = TR("CAFE GUARDADO: GIRA >", "COFFEE KEPT: TURN >");
      } else if (espgNotice == 5) {
        a = TR("CAFE MOLIDO: GIRA >", "GROUND IN: TURN >");
      } else if (espgNotice == 2) {
        a = TR("FALTA LA TAZA", "NO CUP ON SCALE");
      } else if (espgNotice == 13 || (espStep == EspStep::AeroCup && espgNeedsClear)) {
        a = TR("QUITA EL VASO MOLINO", "REMOVE GRINDER CUP");
      } else if (espgNotice == 7) {
        a = TR("FALTA LA AEROPRESS", "NO AEROPRESS");
      } else if (espgNotice == 4 || (espStep == EspStep::AeroBrewer && espgNeedsClear)) {
        a = TR("QUITA LA TAZA", "REMOVE THE CUP");
      } else if (espgNotice == 3 || (espStep == EspStep::GrinderCup && espgNeedsClear)) {
        a = TR("QUITA EL DOSIFICADOR", "REMOVE THE DOSING CUP");
      } else if (net < -2.0f) {
        a = TR("NEGATIVO: CLIC = TARA", "NEGATIVE: CLICK=TARE");
      }
      c = TR("CLIC:TARA GIRA:GUARDA", "CLICK:TARE TURN:SAVE");
    }
  }

  if (a != nullptr) oledDrawText(0, 40, a, 1);
  else if (lineA[0]) oledDrawText(0, 40, lineA, 1);
  if (lineB[0]) oledDrawText(0, 48, lineB, 1);
  if (c != nullptr) {
    oledDrawHLine(0, 55, 128, true);
    oledDrawText(0, 57, c, 1);
  }
}
