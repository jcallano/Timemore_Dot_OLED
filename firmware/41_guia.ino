// ============================================================================
// POUR-OVER GUIADO: ANFITRIÓN DE LA GUÍA DEL NÚCLEO
// La guía (pasos con el encoder, tara en capas, arranque con el primer chorro, vertidos y toques, marcas del
// bloom y del vertido, deshacer, yield y puntos de no retorno) está en el núcleo común:
// src/core/pour_guide.* (core::PourGuide, sin pantalla ni hardware).
// Aquí está lo propio del OLED:
//   - el anfitrión (OledPourHost): báscula, tara, cronómetro, traza, guardado, LED y registro por serie;
//   - la receta editable en la pantalla inicial, sus nombres en pantalla y el LED;
//   - la tabla de tiempos de cada pour-over en la NVS y la retención media del molino (del historial);
//   - los nombres con los que se conocía la guía en el firmware (guideStep, brewStartMs, guideBeansG...),
//     como referencias al estado del núcleo, para que las pantallas (82_pantalla_guia.ino) no cambien.
// Pestaña del sketch: el IDE la concatena tras firmware.ino (orden alfabético).
// ============================================================================

bool r2Paired();
void storeMeasuredBeverage(uint16_t pourId, float bev, float waterG, float doseG);

// Los nombres de siempre, sobre el estado de la guía del núcleo (guideStep está en firmware.ino)
core::PourGuideState& guideState = pourGuide.state();
float& guidePrevTareOffset   = guideState.prevTare;
float& serverRawGrams        = guideState.serverRaw;
float& dripperRawGrams       = guideState.dripperRaw;
float& dripperEmptyRawGrams  = guideState.dripperEmptyRaw;
float& guideBeansG           = guideState.beansG;
float& guideGroundG          = guideState.groundG;
float& guideDoseG            = guideState.doseG;
float& guideCupG             = guideState.cupG;
float& guideEmptyRaw         = guideState.emptyRaw;
uint8_t& guideNotice         = guideState.notice;   // códigos core::GUIDE_NOTICE_*
bool& guidePendingAdvance    = guideState.pending;
bool& guideServerNeedsClear  = guideState.serverNeedsClear;
uint32_t& brewStartMs        = guideState.brewStartMs;
uint32_t& bloomEndMs         = guideState.bloomEndMs;
uint32_t& pourEndMs          = guideState.pourEndMs;
float& bloomWaterG           = guideState.bloomWaterG;
float& waterTotalG           = guideState.waterTotalG;
uint8_t& poursAtBloomEnd     = guideState.poursAtBloomEnd;
float& yieldGrams            = guideState.yieldGrams;
bool& yieldMeasured          = guideState.yieldMeasured;
uint16_t& guidePourId        = guideState.pourId;
float& guidePeakGps          = guideState.peakGps;

static GuideTiming guideTimings[MAX_SAVED_POURS];

// La receta del pour-over, en la guía (antes de cada llamada: se edita en la pantalla inicial)
static void guideSyncRecipe() {
  core::PourRecipe r;
  r.dose        = coffeeDoseGrams;
  r.ratio       = pourRatio;
  r.bloomFactor = bloomFactor;
  pourGuide.setRecipe(r);
}

// ---------------------------------------------------------------------------
// Datos derivados (también los usan la pantalla y el LED)
// ---------------------------------------------------------------------------
// Dosis de este café: la medida (café molido o, si no, granos) o la de la receta
float brewDoseGrams()     { guideSyncRecipe(); return pourGuide.doseGrams(); }
float targetWaterGrams()  { guideSyncRecipe(); return pourGuide.targetWaterGrams(); }
float bloomTargetGrams()  { guideSyncRecipe(); return pourGuide.bloomTargetGrams(); }

// Menú -> Borrar retención: los pour-overs hasta este id dejan de contar para la media (NVS "ret_from")
static uint16_t grinderRetFromPourId = 0;

// Retención media del molino (granos - café molido) en los pour-overs guardados que pesaron las dos cosas.
// Devuelve cuántos hay (0 = ninguno; *avg sin tocar).
uint8_t grinderRetentionAvg(float* avg) {
  float s = 0.0f;
  uint8_t n = 0;
  for (uint8_t i = 0; i < MAX_SAVED_POURS; i++) {
    const GuideTiming& g = guideTimings[i];
    if (g.id == 0 || g.id <= grinderRetFromPourId || g.beansX10 == 0 || g.groundX10 == 0) continue;
    const float r = (static_cast<int>(g.beansX10) - static_cast<int>(g.groundX10)) / 10.0f;
    if (fabsf(r) > 3.0f) continue;   // otro café o un error al pesar, no retención
    s += r;
    n++;
  }
  if (n && avg) *avg = s / n;
  return n;
}

// Granos objetivo: la dosis de la receta más lo que suele quedarse en el molino
float beansTargetGrams() {
  float r = 0.0f;
  if (grinderRetentionAvg(&r) && r > 0.0f) return coffeeDoseGrams + r;
  return coffeeDoseGrams;
}
bool guideBrewStarted()   { return brewStartMs != 0; }
uint32_t brewElapsedMs()  { return pourGuide.brewElapsedMs(millis()); }

// Peso bruto quieto desde hace cuánto (ms); también lo usa la guía de espresso
uint32_t guideStableForMs() { return pourGuide.stableForMs(millis()); }

// Agua vertida: la marcada al acabar de verter, o la que hay ahora
float guideWaterGrams() { return pourGuide.waterGrams(); }

// En Yield: ya no está el V60 (el peso cayó claramente por debajo del agua vertida)
bool guideV60Removed() { return pourGuide.v60Removed(); }

// LED: 0 nada, 1 cerca del agua objetivo (amarillo), 2 objetivo alcanzado (rojo)
uint8_t guideLedLevel() {
  if (brewMode != BrewMode::PourOver || guideStep != GuideStep::Brew || !timerRunning) return 0;
  const float target = targetWaterGrams();
  if (currentWeightGrams >= target) return 2;
  if (currentWeightGrams >= target - 10.0f) return 1;
  return 0;
}

const char* guideStepName(GuideStep s) {
  switch (s) {
    case GuideStep::Ready:    return "POUR-OVER";   // la receta, como "ESPRESSO" o "AEROPRESS" en los suyos
    case GuideStep::Cup:      return TR("VASO", "CUP");
    case GuideStep::Beans:    return TR("GRANOS", "BEANS");
    case GuideStep::Server:   return "SERVER";
    case GuideStep::Dripper:  return "V60";
    case GuideStep::Ground:   return TR("CAFE MOLIDO", "GROUND COFFEE");
    case GuideStep::Bloom:    return "BLOOM";
    case GuideStep::Brew:     return TR("VERTIDOS", "BREW");
    case GuideStep::Drawdown: return "DRAWDOWN";
    case GuideStep::Yield:    return "YIELD";
    case GuideStep::Summary:  return TR("RESUMEN", "SUMMARY");
  }
  return "";
}

uint8_t guideStepNumber(GuideStep s) { return core::PourGuide::stepNumber(s); }
bool guideIsWeighStep(GuideStep s) { return core::PourGuide::isWeighStep(s); }

// ---------------------------------------------------------------------------
// Tiempos de cada pour-over en la NVS (bloom, fin de vertido, toques, server, granos y café molido)
// ---------------------------------------------------------------------------
// Menú -> Borrar retención (pour-over): la media del molino vuelve a empezar con el próximo café.
// Los granos y el café molido de cada registro se conservan.
void clearPourGrinderRetention() {
  grinderRetFromPourId = (nextPourSequenceId > 0) ? static_cast<uint16_t>(nextPourSequenceId - 1) : 0;
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putUShort("ret_from", grinderRetFromPourId);
  p.end();
}

void guideAttachHost();   // después de la clase del anfitrión

void loadGuideTimings() {
  guideAttachHost();
  memset(guideTimings, 0, sizeof(guideTimings));
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, true);
  grinderRetFromPourId = p.getUShort("ret_from", 0);
  if (p.getBytesLength("gt2") == sizeof(guideTimings)) {
    p.getBytes("gt2", guideTimings, sizeof(guideTimings));
  } else {
    // Tabla anterior (12 B por café, sin granos ni café molido): se lee y se pasa a la nueva al guardar
    struct GuideTimingV1 { uint16_t id, bloomEndDs, pourEndDs, bloomWaterX10; uint8_t taps, flags; uint16_t serverX10; };
    static_assert(sizeof(GuideTimingV1) == 12, "GuideTimingV1");
    GuideTimingV1 old[MAX_SAVED_POURS];
    if (p.getBytesLength("gt1") == sizeof(old) && p.getBytes("gt1", old, sizeof(old)) == sizeof(old)) {
      for (uint8_t i = 0; i < MAX_SAVED_POURS; i++) {
        guideTimings[i].id            = old[i].id;
        guideTimings[i].bloomEndDs    = old[i].bloomEndDs;
        guideTimings[i].pourEndDs     = old[i].pourEndDs;
        guideTimings[i].bloomWaterX10 = old[i].bloomWaterX10;
        guideTimings[i].taps          = old[i].taps;
        guideTimings[i].serverX10     = old[i].serverX10;
      }
    }
  }
  pourRatio   = p.getFloat("pr_ratio", 16.0f);
  bloomFactor = p.getFloat("bloom_x", 2.0f);
  waterTempC  = p.getUChar("w_temp", 93);
  p.end();
  if (waterTempC < WATER_TEMP_MIN || waterTempC > WATER_TEMP_MAX) waterTempC = 93;
  if (isnan(pourRatio) || pourRatio < POUR_RATIO_MIN || pourRatio > POUR_RATIO_MAX) pourRatio = 16.0f;
  if (isnan(bloomFactor) || bloomFactor < BLOOM_FACTOR_MIN || bloomFactor > BLOOM_FACTOR_MAX) bloomFactor = 2.0f;
  guideSyncRecipe();
}

void savePourRecipeToNVS() {
  if (demoLiveActive) return;   // la demostración usa su propia receta y al acabar restaura la de siempre
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putFloat("dose_g", coffeeDoseGrams);
  p.putFloat("pr_ratio", pourRatio);
  p.putFloat("bloom_x", bloomFactor);
  p.putUChar("w_temp", waterTempC);
  p.end();
  saveGrindSettings();
}

// Tiempos de un pour-over (nullptr si no los tiene: hecho antes del modo guiado)
const GuideTiming* findGuideTiming(uint16_t id) {
  if (id == 0) return nullptr;
  for (uint8_t i = 0; i < MAX_SAVED_POURS; i++) if (guideTimings[i].id == id) return &guideTimings[i];
  return nullptr;
}

static void storeGuideTiming(uint16_t id) {
  if (id == 0 || demoLiveActive) return;
  uint8_t pick = 0;
  for (uint8_t i = 0; i < MAX_SAVED_POURS; i++) {
    if (guideTimings[i].id == id) { pick = i; break; }
    if (guideTimings[i].id < guideTimings[pick].id) pick = i;   // libre (0) o el más antiguo
  }
  GuideTiming& g = guideTimings[pick];
  memset(&g, 0, sizeof(g));
  g.id            = id;
  g.bloomEndDs    = static_cast<uint16_t>(bloomEndMs / 100UL);
  g.pourEndDs     = static_cast<uint16_t>(pourEndMs / 100UL);
  g.bloomWaterX10 = static_cast<uint16_t>(lroundf(bloomWaterG * 10.0f));
  g.taps          = pourSegmenter.taps();
  g.serverX10     = static_cast<uint16_t>(constrain(lroundf(serverRawGrams * 10.0f), 0L, 65535L));
  g.waterTempC    = waterTempC;
  g.beansX10      = static_cast<uint16_t>(constrain(lroundf(guideBeansG * 10.0f), 0L, 65535L));
  g.groundX10     = static_cast<uint16_t>(constrain(lroundf(guideGroundG * 10.0f), 0L, 65535L));
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putBytes("gt2", guideTimings, sizeof(guideTimings));
  if (p.isKey("gt1")) p.remove("gt1");
  p.end();
}

// ---------------------------------------------------------------------------
// Tara
// ---------------------------------------------------------------------------
// Fija la tara por software sin tocar la Dot (como executeTimemoreTare) y reinicia el motor de caudal
void setTareOffset(float offset) {
  const unsigned long now = millis();
  softwareTareOffset      = offset;
  tareZeroAmbiguous       = false;
  lastTareCommandMs       = now;
  currentWeightGrams      = rawWeightGrams - offset;
  prevActivityWeightGrams = currentWeightGrams;
  flowEngine.reset(currentWeightGrams);
  prevFlowCalcMs          = now;
  traceEvent(TE_TARE, 0, offset);
  uiNeedsImmediateRedraw  = true;
}

// ---------------------------------------------------------------------------
// Anfitrión de la guía: lo que la guía del núcleo necesita del OLED
// ---------------------------------------------------------------------------
class OledPourHost : public core::PourGuideHost {
 public:
  float raw() override { return rawWeightGrams; }
  float net() override { return currentWeightGrams; }
  float tareOffset() override { return softwareTareOffset; }
  void setTare(float offset) override { setTareOffset(offset); }
  void stepChanged() override { triggerLedFlash(); uiNeedsImmediateRedraw = true; }
  void changed() override { uiNeedsImmediateRedraw = true; }
  void flash() override { triggerLedFlash(); }
  void activity() override { registerUserOrScaleActivity(); }
  void log(const char* line) override { Serial.println(line); }
  bool persist() override { return !demoLiveActive; }
  void timerReset() override {
    ::timerRunning     = false;
    timerAccumulatedMs = 0;
  }
  void resetRecording() override { resetLivePourRecording(); }
  void timerStartAt(uint32_t startMs) override {
    timerStartMillis   = startMs;
    timerAccumulatedMs = 0;
    ::timerRunning     = true;
    lastLiveSampleMs   = 0;
  }
  uint32_t timerStopAt(uint32_t nowMs, uint32_t startMs) override {
    if (::timerRunning) {
      timerAccumulatedMs = nowMs - startMs;
      ::timerRunning     = false;
    }
    return timerAccumulatedMs;
  }
  uint32_t timerElapsed(uint32_t nowMs) override {
    return ::timerRunning ? (nowMs - timerStartMillis) + timerAccumulatedMs : timerAccumulatedMs;
  }
  bool timerRunning() override { return ::timerRunning; }
  void traceBegin() override { ::traceBegin(); }
  void traceStop() override { ::traceStop(); }
  void traceSave(uint16_t pourId) override { ::traceSave(pourId); }
  void traceEvent(core::PourTrace e, uint8_t arg, float val) override {
    uint8_t te = 0;
    switch (e) {
      case core::PourTrace::Step:        te = TE_STEP;        break;
      case core::PourTrace::Beans:       te = TE_BEANS;       break;
      case core::PourTrace::Ground:      te = TE_GROUND;      break;
      case core::PourTrace::TimerStart:  te = TE_TIMER_START; break;
      case core::PourTrace::TimerResume: te = TE_TIMER_START; break;   // arg = 1
      case core::PourTrace::TimerStop:   te = TE_TIMER_STOP;  break;
      case core::PourTrace::PourStart:   te = TE_POUR_START;  break;
      case core::PourTrace::PourOk:      te = TE_POUR_OK;     break;
      case core::PourTrace::PourMerged:  te = TE_POUR_MERGED; break;
      case core::PourTrace::Tap:         te = TE_TAP;         break;
      case core::PourTrace::Yield:       te = TE_YIELD;       break;
    }
    ::traceEvent(te, arg, val);
  }
  uint16_t savePour(const core::PourSave& s) override {
    currentPourPulsesCount = s.pulses;
    recordBloomOverride    = s.bloom ? 1 : 0;
    peakFlowRateGps        = s.peakGps;   // sin los picos de los toques de la tetera
    recordWaterOverride    = s.water;
    const bool ok          = finalizeAndSaveCurrentPourOver(s.totalMs);
    recordBloomOverride    = -1;
    recordWaterOverride    = -1.0f;
    pourSavedBannerUntilMs = 0;   // el resumen se ve en su paso, no en un aviso de 2 s
    const uint16_t id      = ok ? lastSavedPourId : 0;
    if (ok) storeGuideTiming(id);
    return id;
  }
  void pourBeverage(uint16_t id, float bev, float water, float dose) override {
    storeMeasuredBeverage(id, bev, water, dose);
  }
  bool r2Paired() override { return ::r2Paired(); }
};
static OledPourHost oledPourHost;
void guideAttachHost() { pourGuide.setHost(&oledPourHost); }

// A la receta sin tocar la tara (demostración 'v')
void guideReset() {
  guideSyncRecipe();
  pourGuide.reset();
}

// ---------------------------------------------------------------------------
// Receta en la pantalla inicial: 1 clic edita la dosis, clic -> ratio, clic -> bloom, clic -> molienda,
// clic -> temperatura del agua, clic -> guarda. La molienda es la del molino para filtrado (46_extraccion).
// Girar ajusta el valor resaltado. 2 o 3 clics guardan y salen. Se guarda en la NVS al salir.
// ---------------------------------------------------------------------------
int8_t guideRecipeField = -1;   // -1 = sin editar, 0 = dosis, 1 = ratio, 2 = bloom, 3 = molienda, 4 = agua (°C)
static constexpr int8_t GUIDE_RECIPE_LAST = 4;

bool guideRecipeEditing() { return guideRecipeField >= 0; }

void guideRecipeDone() {
  if (guideRecipeField < 0) return;
  guideRecipeField = -1;
  savePourRecipeToNVS();
  uiNeedsImmediateRedraw = true;
  Serial.printf("[GUIA] Receta: %.1f g, 1:%.1f (%.0f g), bloom x%.1f (%.0f g), molienda %.1f, agua %u C.\n",
                coffeeDoseGrams, pourRatio, targetWaterGrams(), bloomFactor, bloomTargetGrams(), grindForMode(),
                (unsigned)waterTempC);
}

void guideRecipeClick() {
  if (guideRecipeField < 0)      guideRecipeField = 0;
  else if (guideRecipeField < GUIDE_RECIPE_LAST) guideRecipeField++;
  else                           guideRecipeDone();
  uiNeedsImmediateRedraw = true;
}

void guideRecipeAdjust(int32_t delta) {
  const float d = static_cast<float>(delta);
  if (guideRecipeField == 0) {
    coffeeDoseGrams = constrain(roundf((coffeeDoseGrams + d * 0.5f) * 10.0f) / 10.0f, DOSE_MIN_G, DOSE_MAX_G);
  } else if (guideRecipeField == 1) {
    pourRatio = constrain(roundf((pourRatio + d * 0.1f) * 10.0f) / 10.0f, POUR_RATIO_MIN, POUR_RATIO_MAX);
  } else if (guideRecipeField == 2) {
    bloomFactor = constrain(roundf((bloomFactor + d * 0.5f) * 10.0f) / 10.0f, BLOOM_FACTOR_MIN, BLOOM_FACTOR_MAX);
  } else if (guideRecipeField == 3) {
    nudgeGrind(delta);
  } else if (guideRecipeField == 4) {
    waterTempC = static_cast<uint8_t>(constrain(static_cast<int>(waterTempC) + static_cast<int>(delta),
                                                static_cast<int>(WATER_TEMP_MIN), static_cast<int>(WATER_TEMP_MAX)));
  }
  uiNeedsImmediateRedraw = true;
}

// ---------------------------------------------------------------------------
// Encoder y clics: a la guía del núcleo (la receta, aquí)
// ---------------------------------------------------------------------------
// Giro en pour-over: siguiente / anterior paso. Devuelve true si hay que abrir la medida de TDS
// (al salir del resumen con un R2 vinculado).
bool guideRotate(int dir) {
  if (dir > 0 && guideStep == GuideStep::Ready) guideRecipeDone();   // girar en la receta la guarda
  guideSyncRecipe();
  return pourGuide.rotate(dir, millis());
}

// Tara en pour-over. En los pasos de pesar es 1 clic (y también 2); en la receta, 2 clics. En Bloom,
// Vertidos o Drawdown (solo 2 clics) vuelve a empezar los vertidos; en Yield o Resumen termina.
void guideTare() {
  guideSyncRecipe();
  pourGuide.tare(millis());
}

// Pulsación larga: siguiente vista (guiada, báscula, perfil y, con la cafetera, la del puente)
void guideNextView() {
  uint8_t v = currentScreenView;
  if (v == 0)      v = 1;
  else if (v == 1) v = 2;
  else if (v == 2) v = bookooMachineConnected ? BOOKOO_SCREEN_VIEW : 0;
  else             v = 0;
  currentScreenView = v;
  traceEvent(TE_CLICK, v, 0.0f);
}

// Cada lectura de la báscula (desde processWeightSample, ~10 Hz)
void guideOnWeightSample(unsigned long ms, float raw, float net) {
  traceSample(ms, raw, net, currentFlowRateGps);
  guideSyncRecipe();
  pourGuide.onWeightSample(static_cast<uint32_t>(ms), raw, net, currentFlowRateGps,
                           brewMode == BrewMode::PourOver && shotPhase == ShotPhase::Idle);
}

// Servicio periódico (desde updateFlowAndAutoTimer)
void serviceGuide(unsigned long now) {
  guideSyncRecipe();
  pourGuide.service(static_cast<uint32_t>(now));
}
