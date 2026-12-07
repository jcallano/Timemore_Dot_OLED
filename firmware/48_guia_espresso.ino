// ============================================================================
// ESPRESSO Y AEROPRESS GUIADOS: ANFITRIÓN DE LA GUÍA DEL NÚCLEO
// La guía (pasos, tara en capas, vasos recordados, retención, puntos de no retorno, agua, infusión, prensado
// y bebida) está en el núcleo común: src/core/esp_guide.* (core::EspGuide, sin pantalla ni hardware).
// Aquí está lo propio del OLED:
//   - el anfitrión (OledEspHost): báscula, tara, shot, cronómetro, NVS, LED y registro por serie;
//   - la receta editable en la pantalla inicial (1 clic edita, girar ajusta, el último clic guarda);
//   - los nombres con los que se conocía la guía en el firmware (espStep, espgBeansG, aeroStartMs...), como
//     referencias al estado del núcleo, para que las pantallas (82_pantalla_guia.ino) no cambien.
// Con el puente BooKoo y la cafetera conectada, en espresso manda la cafetera: este guiado no se usa.
// Las AeroPress se guardan en el historial de pour-over con method = 1 (se ven como "A<n>").
// Pestaña del sketch: el IDE la concatena tras firmware.ino (orden alfabético).
// ============================================================================

void espressoArmShot();
void espressoClick();
void espressoDisarm();
void espressoCancelShot();
bool r2Paired();
bool finalizeAndSaveCurrentPourOver(unsigned long totalElapsedMs);
void storeMeasuredBeverage(uint16_t pourId, float bev, float waterG, float doseG);
uint32_t guideStableForMs();
void clearPourGrinderRetention();   // 41_guia.ino

static constexpr uint16_t AERO_STEEP_MIN_S = 10;
static constexpr uint16_t AERO_STEEP_MAX_S = 600;

// Los nombres de siempre, sobre el estado de la guía del núcleo (espStep está en firmware.ino)
core::EspGuideState& espgState = espGuide.state();
float& espgDoserG          = espgState.doserG;
float& espgBeansG          = espgState.beansG;
float& espgGrinderG        = espgState.grinderG;
float& espgGroundG         = espgState.groundG;
float& espgCupG            = espgState.cupG;
uint16_t& espgShotId       = espgState.shotId;
bool& espgPending          = espgState.pending;
uint8_t& espgNotice        = espgState.notice;   // códigos core::ESPG_NOTICE_* / ESPG_WARN_*
uint8_t& espgWarn          = espgState.warn;
bool& espgNeedsClear       = espgState.needsClear;
float& espgKnownDoser      = espgState.knownDoser;
float& espgKnownGrinder    = espgState.knownGrinder;
float& espgKnownCup        = espgState.knownCup;
float& espgKnownCupA       = espgState.knownCupA;
float& aeroCupRaw          = espgState.aeroCupRaw;
float& aeroWaterG          = espgState.aeroWaterG;
uint32_t& aeroStartMs      = espgState.aeroStartMs;
uint32_t& aeroSteepEndMs   = espgState.aeroSteepEndMs;
float& aeroYieldG          = espgState.aeroYieldG;
bool& aeroYieldMeasured    = espgState.aeroYieldMeasured;
uint16_t& aeroPourId       = espgState.aeroPourId;

int8_t espgRecipeField = -1;   // -1 sin editar; espresso: 0 dosis, 1 ratio, 2 tiempo, 3 molienda;
                               // AeroPress: 0 dosis, 1 ratio, 2 infusión, 3 agua °C, 4 molienda, 5 método

bool espgIsAero() { return brewMode == BrewMode::AeroPress; }

// Guiado en uso: AeroPress, o espresso sin la cafetera conectada por el puente
bool espgActive() {
  if (brewMode == BrewMode::AeroPress) return true;
  return brewMode == BrewMode::Espresso && !(bookooBridgeEnabled && bookooMachineConnected);
}

// Dosis de la receta del modo
float espgRecipeDose() { return espgIsAero() ? aeroDoseGrams : espDoseGrams; }

// La receta del modo, en la guía (antes de cada llamada: se edita aquí y en el menú)
static void espgSyncRecipe() {
  core::EspRecipe r;
  r.aero         = espgIsAero();
  r.dose         = espgRecipeDose();
  r.aeroRatio    = aeroRatio;
  r.aeroSteepSec = aeroSteepSec;
  r.aeroInverted = aeroInverted;
  espGuide.setRecipe(r);
}

// Dosis medida (café molido o, si no, granos); 0 = la de la receta
float espgDoseGrams() {
  if (!espgActive()) return 0.0f;
  return espGuide.doseGrams();
}
float aeroDoseNow()      { espgSyncRecipe(); return espGuide.aeroDoseNow(); }
float aeroTargetWaterG() { espgSyncRecipe(); return espGuide.aeroTargetWaterG(); }
uint32_t aeroElapsedMs() { return espGuide.aeroElapsedMs(millis()); }
uint8_t espgRetentionAvg(float* avg) { return espGuide.retentionAvg(avg); }
float espgBeansTargetGrams() { espgSyncRecipe(); return espGuide.beansTargetGrams(); }

const char* espgStepName(EspStep s) {
  switch (s) {
    case EspStep::Recipe:      return espgIsAero() ? "AEROPRESS" : "ESPRESSO";
    case EspStep::DoserCup:    return TR("DOSIFICADOR", "DOSING CUP");
    case EspStep::Beans:       return TR("GRANOS", "BEANS");
    case EspStep::GrinderCup:  return TR("VASO MOLINO", "GRINDER CUP");
    case EspStep::Ground:      return TR("CAFE MOLIDO", "GROUND COFFEE");
    case EspStep::Puck:        return "PUCK";
    case EspStep::Cup:         return TR("TAZA", "CUP");
    case EspStep::Shot:        return "SHOT";
    case EspStep::Summary:     return TR("RESUMEN", "SUMMARY");
    case EspStep::AeroCup:     return TR("TU TAZA", "YOUR MUG");   // la de beber, no la AeroPress
    case EspStep::AeroBrewer:  return "AEROPRESS";
    case EspStep::AeroWater:   return TR("AGUA", "WATER");
    case EspStep::AeroSteep:   return TR("INFUSION", "STEEP");
    case EspStep::AeroPlunge:  return TR("PRENSADO", "PRESS");
    case EspStep::AeroYield:   return TR("BEBIDA", "BEVERAGE");
    case EspStep::AeroSummary: return TR("RESUMEN", "SUMMARY");
  }
  return "";
}

uint8_t espgStepNumber(EspStep s) { return core::EspGuide::stepNumber(s); }
uint8_t espgStepTotal() { return espgIsAero() ? 11 : 8; }
bool espgIsWeighStep(EspStep s) { return core::EspGuide::isWeighStep(s); }

// ---------------------------------------------------------------------------
// Anfitrión de la guía: lo que la guía del núcleo necesita del OLED
// ---------------------------------------------------------------------------
static void aeroStoreTiming(uint16_t id, uint32_t steepEndMs);

class OledEspHost : public core::EspGuideHost {
 public:
  float raw() override { return rawWeightGrams; }
  float net() override { return currentWeightGrams; }
  float tareOffset() override { return softwareTareOffset; }
  void setTare(float offset) override { setTareOffset(offset); }
  uint32_t stableForMs() override { return guideStableForMs(); }
  uint32_t msSinceTare() override { return static_cast<uint32_t>(millis() - lastTareCommandMs); }
  void stepChanged() override { triggerLedFlash(); uiNeedsImmediateRedraw = true; }
  void changed() override { uiNeedsImmediateRedraw = true; }
  void flash() override { triggerLedFlash(); }
  void activity() override { registerUserOrScaleActivity(); }
  void log(const char* line) override { Serial.println(line); }
  bool persist() override { return !demoLiveActive; }   // báscula simulada o demo: solo en RAM
  void saveVessel(core::Vessel v, float grams) override {
    const char* key = v == core::Vessel::Doser ? "v_dos" : v == core::Vessel::Grinder ? "v_mol"
                    : v == core::Vessel::Cup   ? "v_taza" : "v_tazaA";
    Preferences p;
    p.begin(NVS_POUR_NAMESPACE, false);
    p.putFloat(key, grams);
    p.end();
  }
  void saveRetention(const int16_t* ret, uint8_t n) override {
    int16_t buf[core::ESPG_RET_N] = {0};
    memcpy(buf, ret, sizeof(int16_t) * n);
    Preferences p;
    p.begin(NVS_POUR_NAMESPACE, false);
    p.putBytes("e_ret", buf, sizeof(buf));
    p.putUChar("e_retn", n);
    p.end();
  }
  void armShot() override { espressoArmShot(); }
  void disarmShot() override { espressoDisarm(); }
  void shotClick() override { espressoClick(); }
  bool shotIdle() override { return shotPhase == ShotPhase::Idle; }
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
  uint16_t aeroSave(uint32_t totalMs, uint32_t steepEndMs, float water, float dose) override {
    currentPourPulsesCount = 1;
    recordBloomOverride    = 0;
    recordWaterOverride    = water;
    recordDoseOverride     = dose;
    recordMethod           = 1;
    const bool ok          = finalizeAndSaveCurrentPourOver(totalMs);
    recordBloomOverride    = -1;
    recordWaterOverride    = -1.0f;
    recordDoseOverride     = -1.0f;
    recordMethod           = 0;
    pourSavedBannerUntilMs = 0;   // el resumen se ve en su paso
    const uint16_t id      = ok ? lastSavedPourId : 0;
    if (ok) aeroStoreTiming(id, steepEndMs);
    return id;
  }
  void aeroBeverage(uint16_t id, float bev, float water, float dose) override {
    storeMeasuredBeverage(id, bev, water, dose);
  }
  bool r2Paired() override { return ::r2Paired(); }
};
static OledEspHost oledEspHost;

// Tiempos de la AeroPress en la tabla de los pour-overs: pourEndDs = fin de la infusión, taps = invertida
static void aeroStoreTiming(uint16_t id, uint32_t steepEndMs) {
  if (id == 0 || demoLiveActive) return;
  uint8_t pick = 0;
  for (uint8_t i = 0; i < MAX_SAVED_POURS; i++) {
    if (guideTimings[i].id == id) { pick = i; break; }
    if (guideTimings[i].id < guideTimings[pick].id) pick = i;
  }
  GuideTiming& g = guideTimings[pick];
  memset(&g, 0, sizeof(g));
  g.id         = id;
  g.pourEndDs  = static_cast<uint16_t>(steepEndMs / 100UL);
  g.taps       = aeroInverted ? 1 : 0;
  g.serverX10  = static_cast<uint16_t>(constrain(lroundf(espgCupG * 10.0f), 0L, 65535L));
  g.waterTempC = aeroTempC;
  g.beansX10   = static_cast<uint16_t>(constrain(lroundf(espgBeansG * 10.0f), 0L, 65535L));
  g.groundX10  = static_cast<uint16_t>(constrain(lroundf(espgGroundG * 10.0f), 0L, 65535L));
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putBytes("gt2", guideTimings, sizeof(guideTimings));
  p.end();
}

// ---------------------------------------------------------------------------
// NVS: pesos de los vasos, retenciones y receta de la AeroPress
// ---------------------------------------------------------------------------
static float espgSaneWeight(float v) { return (isnan(v) || v < 0.0f || v > 2000.0f) ? 0.0f : v; }

void loadEspGuide() {
  espGuide.setHost(&oledEspHost);
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, true);
  espGuide.setKnownVessels(espgSaneWeight(p.getFloat("v_dos", 0.0f)), espgSaneWeight(p.getFloat("v_mol", 0.0f)),
                           espgSaneWeight(p.getFloat("v_taza", 0.0f)), espgSaneWeight(p.getFloat("v_tazaA", 0.0f)));
  int16_t ret[core::ESPG_RET_N] = {0};
  uint8_t retN = 0;
  if (p.getBytesLength("e_ret") == sizeof(ret)) {
    p.getBytes("e_ret", ret, sizeof(ret));
    retN = p.getUChar("e_retn", 0);
  }
  espGuide.setRetention(ret, retN);
  aeroDoseGrams = p.getFloat("a_dose", 15.0f);
  aeroRatio     = p.getFloat("a_ratio", 15.0f);
  aeroSteepSec  = p.getUShort("a_steep", 120);
  aeroTempC     = p.getUChar("a_temp", 90);
  aeroInverted  = p.getBool("a_inv", false);
  p.end();
  if (isnan(aeroDoseGrams) || aeroDoseGrams < DOSE_MIN_G || aeroDoseGrams > DOSE_MAX_G) aeroDoseGrams = 15.0f;
  if (isnan(aeroRatio) || aeroRatio < 5.0f || aeroRatio > 20.0f) aeroRatio = 15.0f;
  if (aeroSteepSec < AERO_STEEP_MIN_S || aeroSteepSec > AERO_STEEP_MAX_S) aeroSteepSec = 120;
  if (aeroTempC < WATER_TEMP_MIN || aeroTempC > WATER_TEMP_MAX) aeroTempC = 90;
  espgSyncRecipe();
}

// Orden serie '?': los vasos que recuerda (para simular con pesos que no disparen "otro vaso")
void espgPrintKnownVessels() {
  float r = 0.0f;
  const uint8_t n = espgRetentionAvg(&r);
  Serial.printf("[ESPG] Vasos: dosificador %.1f g, molino %.1f g, taza %.1f g, taza AeroPress %.1f g | "
                "retencion media %+.1f g (%u cafes) | goteo aprendido del espresso %.2f g\n",
                espgKnownDoser, espgKnownGrinder, espgKnownCup, espgKnownCupA, n ? r : 0.0f, n, espRebaseAvgGrams);
}

static void saveAeroRecipe() {
  if (demoLiveActive) return;
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putFloat("a_dose", aeroDoseGrams);
  p.putFloat("a_ratio", aeroRatio);
  p.putUShort("a_steep", aeroSteepSec);
  p.putUChar("a_temp", aeroTempC);
  p.putBool("a_inv", aeroInverted);
  p.end();
}

// Menú -> Borrar retención: el molino vuelve a empezar su media en todos los métodos (pour-over por un
// lado; espresso y AeroPress por otro). Los granos objetivo vuelven a ser la dosis de la receta.
void clearGrinderRetention() {
  espGuide.clearRetention();
  clearPourGrinderRetention();
  Serial.println("[MOLINO] Retencion media borrada (todos los metodos).");
}

// Shot guardado (o descartado por corto) desde serviceEspressoShot
void espgOnShotStored(bool saved) {
  if (!espgActive() || espStep != EspStep::Shot) return;
  if (saved) pourSavedBannerUntilMs = 0;   // el resumen se ve en su paso
  espgSyncRecipe();
  espGuide.onShotStored(saved, lastSavedShotId, millis());
}

// ---------------------------------------------------------------------------
// Receta en la pantalla inicial: 1 clic edita el primer campo, cada clic pasa al siguiente y el último
// guarda. Girar ajusta. 2 clics guardan y salen.
// ---------------------------------------------------------------------------
bool espgRecipeEditing() { return espgRecipeField >= 0; }
static int8_t espgRecipeLast() { return espgIsAero() ? 5 : 3; }

void espgRecipeDone() {
  if (espgRecipeField < 0) return;
  espgRecipeField = -1;
  saveGrindSettings();
  uiNeedsImmediateRedraw = true;
  if (espgIsAero()) {
    saveAeroRecipe();
    Serial.printf("[ESPG] Receta AeroPress: %.1f g x 1:%.1f = %.0f g, infusion %u s, %u C, molienda %.1f, %s.\n",
                  aeroDoseGrams, aeroRatio, aeroDoseGrams * aeroRatio, aeroSteepSec, aeroTempC, grindAero,
                  aeroInverted ? "invertida" : "estandar");
  } else {
    saveEspressoSettings();
    Serial.printf("[ESPG] Receta: %.1f g x 1:%.1f = %.1f g en %u s, molienda %.1f.\n", espDoseGrams, espRatio,
                  espDoseGrams * espRatio, espTargetSec, grindEsp);
  }
}

static void espgRecipeClick() {
  if (espgRecipeField < 0)                     espgRecipeField = 0;
  else if (espgRecipeField < espgRecipeLast()) espgRecipeField++;
  else                                         espgRecipeDone();
  uiNeedsImmediateRedraw = true;
}

void espgRecipeAdjust(int32_t delta) {
  const float d = static_cast<float>(delta);
  if (espgIsAero()) {
    switch (espgRecipeField) {
      case 0: aeroDoseGrams = constrain(roundf((aeroDoseGrams + d * 0.5f) * 10.0f) / 10.0f, DOSE_MIN_G, DOSE_MAX_G); break;
      case 1: aeroRatio = constrain(roundf((aeroRatio + d * 0.5f) * 10.0f) / 10.0f, 5.0f, 20.0f); break;
      case 2: aeroSteepSec = static_cast<uint16_t>(constrain(static_cast<int>(aeroSteepSec) + static_cast<int>(delta) * 5,
                                                             static_cast<int>(AERO_STEEP_MIN_S), static_cast<int>(AERO_STEEP_MAX_S)));
              break;
      case 3: aeroTempC = static_cast<uint8_t>(constrain(static_cast<int>(aeroTempC) + static_cast<int>(delta),
                                                         static_cast<int>(WATER_TEMP_MIN), static_cast<int>(WATER_TEMP_MAX)));
              break;
      case 4: nudgeGrind(delta); break;
      case 5: aeroInverted = !aeroInverted; break;
      default: break;
    }
    uiNeedsImmediateRedraw = true;
    return;
  }
  if (espgRecipeField == 0) {
    espDoseGrams = constrain(roundf((espDoseGrams + d * 0.1f) * 10.0f) / 10.0f, ESP_DOSE_MIN_G, ESP_DOSE_MAX_G);
  } else if (espgRecipeField == 1) {
    espRatio = constrain(roundf((espRatio + d * 0.1f) * 10.0f) / 10.0f, ESP_RATIO_MIN, ESP_RATIO_MAX);
  } else if (espgRecipeField == 2) {
    espTargetSec = static_cast<uint8_t>(constrain(static_cast<int>(espTargetSec) + static_cast<int>(delta),
                                                  static_cast<int>(ESP_TIME_MIN_S), static_cast<int>(ESP_TIME_MAX_S)));
  } else if (espgRecipeField == 3) {
    nudgeGrind(delta);
  }
  uiNeedsImmediateRedraw = true;
}

// ---------------------------------------------------------------------------
// Encoder y clics: a la guía del núcleo (la receta, aquí)
// ---------------------------------------------------------------------------
// Giro. Devuelve true si hay que abrir la medida de TDS (al salir del resumen con un R2 vinculado).
bool espgRotate(int dir) {
  if (dir > 0 && espStep == EspStep::Recipe) espgRecipeDone();   // girar en la receta la guarda
  espgSyncRecipe();
  return espGuide.rotate(dir, millis());
}

void espgClick() {
  if (espStep == EspStep::Recipe) {
    if (currentScreenView == 0) espgRecipeClick();
    return;
  }
  espgSyncRecipe();
  espGuide.click(millis());
}

// 2 clics (con el shot parado; en marcha cortan, ver tareAndResetStopwatch)
void espgDoubleClick() {
  if (espStep == EspStep::Recipe && espgRecipeEditing()) {
    espgRecipeDone();
    return;
  }
  espgSyncRecipe();
  espGuide.doubleClick(millis());
}

// Servicio periódico (desde updateFlowAndAutoTimer)
void serviceEspGuide(unsigned long now) {
  if (!espgActive()) return;
  espgSyncRecipe();
  espGuide.service(static_cast<uint32_t>(now));
}

// Vuelta a Receta sin tocar la tara (al cambiar de modo)
void espgReset() {
  espGuide.reset();
  espgRecipeField = -1;
}
