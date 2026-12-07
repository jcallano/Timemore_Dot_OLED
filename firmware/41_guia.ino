// ============================================================================
// POUR-OVER GUIADO
//   Listo -> Vaso -> Granos -> Server -> V60 -> Café molido -> Bloom -> Vertidos -> Drawdown -> Yield -> Resumen
// Controles, iguales en todos los pasos de pesar (Vaso, Granos, Server, V60, Café molido):
//   - Al entrar en el paso la báscula se tara sola (el objeto de ese paso va encima de lo anterior).
//   - GIRAR a la derecha GUARDA lo que marca la báscula y avanza. Si el peso se mueve, espera a que se
//     quede quieto (como mucho 3 s) y avanza solo. Volver atrás y girar otra vez lo pesa de nuevo.
//   - 1 CLIC = tara (por si la báscula no estaba a cero o se puso algo de más).
//   - Vaso, Granos y Café molido son opcionales (con ~0 g se saltan); Server y V60 no dejan avanzar vacíos.
//   - Café molido: con el café ya en el V60, la tara no se hace (lo borraría con el filtro ya mojado).
// Tara en capas sobre la tara por software de siempre (softwareTareOffset): se guardan los brutos del
// server (serverRawGrams) y del V60 (dripperEmptyRawGrams); al quitar el V60, la bebida = bruto - server.
// El Server se tara contra la báscula vacía de Listo (no hace falta quitar el vaso antes de girar).
// Granos - café molido = retención del molino. El café molido (o los granos) es la dosis real: el agua
// objetivo y el bloom se recalculan con ella.
// El cronómetro arranca solo con el primer chorro que deja agua (no con un toque de la tetera) y para al
// pasar a Yield, que es cuando se guarda el pour-over.
// Pestaña del sketch: el IDE la concatena tras firmware.ino (orden alfabético).
// ============================================================================

bool r2Paired();
void storeMeasuredBeverage(uint16_t pourId, float bev, float waterG, float doseG);

static constexpr uint32_t GUIDE_STEP_LOCK_MS  = 350;    // un giro rápido no salta varios pasos
static constexpr float    GUIDE_START_GAIN_G  = 2.0f;   // agua que arranca el cronómetro
static constexpr float    GUIDE_STABLE_BAND_G = 0.3f;   // "estable": el bruto no se mueve más que esto
static constexpr uint32_t GUIDE_STABLE_MS     = 700;    // ... durante este tiempo

float guidePrevTareOffset   = 0.0f;   // tara de antes del server (para deshacer y para volver a Listo)
float serverRawGrams        = 0.0f;   // bruto con el server vacío
float dripperRawGrams       = 0.0f;   // bruto con server + V60 + café
float dripperEmptyRawGrams  = 0.0f;   // bruto con server + V60 sin el café
float cupRawGrams           = 0.0f;   // bruto con el vaso dosificador vacío
float guideBeansG           = 0.0f;   // granos pesados en este café (0 = no se pesaron)
float guideGroundG          = 0.0f;   // café molido pesado en el V60 (0 = no se pesó)
float guideDoseG            = 0.0f;   // dosis medida de este café (0 = la de la receta)
float guideCupG             = 0.0f;   // vaso dosificador (0 = no se pesó)
float guideEmptyRaw         = 0.0f;   // bruto con la báscula vacía (al salir de Listo): tara del Server
static float guideEntryTare[16];      // tara de cada paso al entrar (por GuideStep): para volver atrás
static bool guideStepSaved[16];       // el paso ya se guardó en este café (por GuideStep)
static bool guideEntryValid[16];      // ... y ya se entró en él (su tara de entrada vale)
uint8_t guideNotice         = 0;      // aviso en pantalla: 1 = café guardado (no se tara), 2 = falta el objeto,
                                      // 3 = quita el vaso, 4 = vertido empezado, 5 = café puesto (no hay vuelta atrás)
unsigned long guideNoticeUntilMs = 0;
bool guidePendingAdvance    = false;  // se giró: guarda y avanza cuando el peso lleva quieto lo suficiente
unsigned long guidePendingSinceMs = 0;
static constexpr uint32_t GUIDE_SAVE_SETTLE_MS = 600;  // tras girar, el peso que llega tarde (dejar el objeto)
bool guideRevisit           = false;  // se volvió a este paso hacia atrás: si no se toca nada, avanzar conserva
float guideRevisitRaw       = 0.0f;   // ... el bruto al volver
bool guideServerNeedsClear  = false;  // al entrar en Server seguía algo en la báscula (el vaso): hay que quitarlo
static float guideServerLeftover = 0.0f;  // lo que sobraba al entrar (el vaso con los granos)
static float guideServerMaxRaw   = 0.0f;  // bruto máximo en el paso (para ver cuándo se quitó el vaso)
// Marcas deshechas al girar atrás en Vertidos o Drawdown: si se vuelve hacia delante en menos de
// GUIDE_UNDO_KEEP_MS (una muesca atrás sin querer), se recuperan en lugar de marcar de nuevo más tarde
static constexpr uint32_t GUIDE_UNDO_KEEP_MS = 10000;
static unsigned long guideUndoMs = 0;
static uint32_t guideUndoBloomEndMs = 0, guideUndoPourEndMs = 0;
static float guideUndoBloomWaterG = 0.0f, guideUndoWaterTotalG = 0.0f;
static uint8_t guideUndoPoursAtBloomEnd = 0;
unsigned long brewStartMs   = 0;      // inicio del cronómetro (0 = aún no ha caído agua)
uint32_t bloomEndMs         = 0;      // ms desde el inicio (0 = sin bloom)
uint32_t pourEndMs          = 0;      // ms desde el inicio en que acabó de verter (0 = aún no)
float bloomWaterG           = 0.0f;
float waterTotalG           = 0.0f;
uint8_t poursAtBloomEnd     = 0;
float yieldGrams            = 0.0f;
bool yieldMeasured          = false;
uint16_t guidePourId        = 0;      // pour-over guardado al pasar a Yield (0 = no se guardó)
float guidePeakGps          = 0.0f;   // caudal máximo de los vertidos aceptados (sin los toques)
static float guideCandPeakGps = 0.0f; // ... del candidato en curso
static unsigned long guideLastStepMs = 0;
static float guideStableRef = 0.0f;
static unsigned long guideStableSinceMs = 0;
static float guideYieldCandidate = 0.0f;
static unsigned long guideYieldSinceMs = 0;

static GuideTiming guideTimings[MAX_SAVED_POURS];

// ---------------------------------------------------------------------------
// Datos derivados (también los usan la pantalla y el LED)
// ---------------------------------------------------------------------------
// Dosis de este café: la medida (café molido o, si no, granos) o la de la receta
float brewDoseGrams()     { return guideDoseG > 0.1f ? guideDoseG : coffeeDoseGrams; }
float targetWaterGrams()  { return brewDoseGrams() * pourRatio; }
float bloomTargetGrams()  { return brewDoseGrams() * bloomFactor; }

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

uint32_t brewElapsedMs() {
  if (brewStartMs == 0) return 0;
  return timerRunning ? (millis() - timerStartMillis) + timerAccumulatedMs : timerAccumulatedMs;
}

// Peso bruto quieto desde hace cuánto (ms)
uint32_t guideStableForMs() {
  return guideStableSinceMs == 0 ? 0 : static_cast<uint32_t>(millis() - guideStableSinceMs);
}

// Agua vertida: la marcada al acabar de verter, o la que hay ahora
float guideWaterGrams() {
  if (pourEndMs != 0) return waterTotalG;
  return currentWeightGrams > 0.0f ? currentWeightGrams : 0.0f;
}

// En Yield: ya no está el V60 (el peso cayó claramente por debajo del agua vertida)
bool guideV60Removed() {
  return brewStartMs != 0 && waterTotalG > 20.0f && currentWeightGrams < waterTotalG - 20.0f;
}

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

// Número del paso en pantalla (1..10; Listo = 0)
uint8_t guideStepNumber(GuideStep s) {
  switch (s) {
    case GuideStep::Ready:    return 0;
    case GuideStep::Cup:      return 1;
    case GuideStep::Beans:    return 2;
    case GuideStep::Server:   return 3;
    case GuideStep::Dripper:  return 4;
    case GuideStep::Ground:   return 5;
    case GuideStep::Bloom:    return 6;
    case GuideStep::Brew:     return 7;
    case GuideStep::Drawdown: return 8;
    case GuideStep::Yield:    return 9;
    case GuideStep::Summary:  return 10;
  }
  return 0;
}

// Pasos de pesar: girar guarda el peso; 1 clic tara
bool guideIsWeighStep(GuideStep s) {
  return s == GuideStep::Cup || s == GuideStep::Beans || s == GuideStep::Server || s == GuideStep::Dripper ||
         s == GuideStep::Ground;
}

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

void loadGuideTimings() {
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
// Tara y cronómetro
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

static void guideResetBrewMarks() {
  guideUndoBloomEndMs = 0;
  guideUndoPourEndMs  = 0;
  brewStartMs     = 0;
  bloomEndMs      = 0;
  pourEndMs       = 0;
  bloomWaterG     = 0.0f;
  waterTotalG     = 0.0f;
  poursAtBloomEnd = 0;
  yieldGrams      = 0.0f;
  yieldMeasured   = false;
  guidePourId     = 0;
  guidePeakGps    = 0.0f;
  guideCandPeakGps = 0.0f;
}

// Bloom armado: el cronómetro espera al primer chorro
static void guideArmBrew() {
  timerRunning       = false;
  timerAccumulatedMs = 0;
  resetLivePourRecording();
  pourSegmenter.reset();
  guideResetBrewMarks();
}

static void guideStartTimer(unsigned long atMs) {
  brewStartMs        = atMs;
  timerStartMillis   = atMs;
  timerAccumulatedMs = 0;
  timerRunning       = true;
  lastLiveSampleMs   = 0;
  traceEvent(TE_TIMER_START, 0, 0.0f);
  Serial.printf("[GUIA] Cronometro en marcha (primer chorro, %lu ms antes).\n", (unsigned long)(millis() - atMs));
}

static void guideCancelBrew() {
  guideArmBrew();
  Serial.println("[GUIA] Preparacion cancelada.");
}

// Para el cronómetro y guarda el pour-over (al pasar a Yield)
static void guideStopAndSave(unsigned long now) {
  yieldMeasured     = false;
  guideYieldSinceMs = 0;
  if (brewStartMs == 0) { guidePourId = 0; return; }
  if (timerRunning) {
    timerAccumulatedMs = now - brewStartMs;
    timerRunning       = false;
    traceEvent(TE_TIMER_STOP, 0, timerAccumulatedMs / 100.0f);
  }
  if (pourEndMs == 0) {
    pourEndMs   = timerAccumulatedMs;
    waterTotalG = currentWeightGrams;
  }
  const uint8_t pours  = pourSegmenter.livePours(currentWeightGrams);
  const bool bloom     = bloomEndMs > 0 && bloomWaterG >= 1.0f;
  const uint8_t inBrew = pours > poursAtBloomEnd ? static_cast<uint8_t>(pours - poursAtBloomEnd) : 0;
  currentPourPulsesCount = bloom ? static_cast<uint8_t>(inBrew + 1) : (pours > 0 ? pours : 1);
  recordBloomOverride    = bloom ? 1 : 0;
  peakFlowRateGps        = guidePeakGps;   // sin los picos de los toques de la tetera
  recordWaterOverride    = waterTotalG;
  const bool ok          = finalizeAndSaveCurrentPourOver(timerAccumulatedMs);
  recordBloomOverride    = -1;
  recordWaterOverride    = -1.0f;
  pourSavedBannerUntilMs = 0;   // el resumen se ve en su paso, no en un aviso de 2 s
  guidePourId = ok ? lastSavedPourId : 0;
  if (ok) storeGuideTiming(guidePourId);
}

// Dosis medida de este café: ninguna (vuelve la de la receta)
static void guideClearDose() {
  guideBeansG         = 0.0f;
  guideGroundG        = 0.0f;
  guideDoseG          = 0.0f;
  guideCupG           = 0.0f;
  memset(guideStepSaved, 0, sizeof(guideStepSaved));
  memset(guideEntryValid, 0, sizeof(guideEntryValid));
}

// Vuelta a Listo: la tara de antes de empezar; el pour-over terminado queda en el historial
static void guideFinish() {
  guidePendingAdvance = false;
  setTareOffset(guidePrevTareOffset);
  traceStop();
  timerRunning       = false;
  timerAccumulatedMs = 0;
  guideResetBrewMarks();
  guideClearDose();
}

// A Listo sin tocar la tara (demostración 'v')
void guideReset() {
  guideClearDose();
  guidePendingAdvance = false;
  traceStop();
  timerRunning       = false;
  timerAccumulatedMs = 0;
  guideResetBrewMarks();
  guideStep          = GuideStep::Ready;
  guideLastStepMs    = 0;
}

static void guideGoTo(GuideStep s) {
  guideStep       = s;
  guideLastStepMs = millis();
  traceEvent(TE_STEP, static_cast<uint8_t>(s), 0.0f);
  triggerLedFlash();
  uiNeedsImmediateRedraw = true;
  Serial.printf("[GUIA] Paso: %s\n", guideStepName(s));
}

static void guideShowNotice(uint8_t code) {
  guideNotice            = code;
  guideNoticeUntilMs     = millis() + 2500UL;
  uiNeedsImmediateRedraw = true;
}

// Entrar en un paso de pesar: hacia delante, tara con lo que hay (el Server, con la báscula vacía de
// Listo); hacia atrás, la tara que tenía al entrar la primera vez, para volver a pesar lo mismo.
static void guideEnterWeigh(GuideStep s, bool forward) {
  const uint8_t k = static_cast<uint8_t>(s);
  float tare;
  if (!guideEntryValid[k]) forward = true;   // nunca se entró: se tara como la primera vez
  guideEntryValid[k] = true;
  if (!forward)                   tare = guideEntryTare[k];
  else if (s == GuideStep::Server) tare = guideEmptyRaw;
  else                            tare = rawWeightGrams;
  guideEntryTare[k] = tare;
  setTareOffset(tare);
  guideRevisit    = !forward;
  guideRevisitRaw = rawWeightGrams;
  // Server: si sigue el vaso (o lo que sea) sobre la báscula, primero hay que quitarlo
  guideServerNeedsClear = forward && s == GuideStep::Server && (rawWeightGrams - guideEmptyRaw) >= 5.0f;
  guideServerLeftover   = rawWeightGrams - guideEmptyRaw;
  guideServerMaxRaw     = rawWeightGrams;
  guideGoTo(s);
}

// Guarda lo que marca la báscula en el paso actual. false = no se puede avanzar (Server o V60 vacíos).
static bool guideSaveStep() {
  guideStepSaved[static_cast<uint8_t>(guideStep)] = true;   // (se desmarca si no se puede avanzar)
  const float raw = rawWeightGrams;
  const float net = raw - softwareTareOffset;
  const bool has  = net >= 1.0f && net <= 2000.0f;
  const float g   = roundf(net * 10.0f) / 10.0f;
  switch (guideStep) {
    case GuideStep::Cup:
      guideCupG = has ? g : 0.0f;
      if (has) Serial.printf("[GUIA] Vaso: %.1f g.\n", g);
      break;
    case GuideStep::Beans:
      guideBeansG = (has && g <= 100.0f) ? g : 0.0f;
      guideDoseG  = guideBeansG;
      if (guideBeansG > 0.0f) {
        traceEvent(TE_BEANS, 0, guideBeansG);
        Serial.printf("[GUIA] Granos: %.1f g.\n", guideBeansG);
      }
      break;
    case GuideStep::Server:
      if (guideServerNeedsClear) { guideShowNotice(3); guideStepSaved[static_cast<uint8_t>(guideStep)] = false; return false; }
      if (!has) { guideShowNotice(2); guideStepSaved[static_cast<uint8_t>(guideStep)] = false; return false; }
      serverRawGrams = raw;
      Serial.printf("[GUIA] Server: %.1f g (bruto %.1f).\n", g, raw);
      break;
    case GuideStep::Dripper:
      if (!has) { guideShowNotice(2); guideStepSaved[static_cast<uint8_t>(guideStep)] = false; return false; }
      dripperEmptyRawGrams = raw;
      dripperRawGrams      = raw;
      Serial.printf("[GUIA] V60: %.1f g.\n", g);
      break;
    case GuideStep::Ground:
      if (has && g <= 100.0f) {
        guideGroundG = g;
        guideDoseG   = g;
        traceEvent(TE_GROUND, 0, g);
        if (guideBeansG > 0.0f) Serial.printf("[GUIA] Cafe molido: %.1f g (retencion %+.1f g).\n", g, guideBeansG - g);
        else                    Serial.printf("[GUIA] Cafe molido: %.1f g.\n", g);
      } else {
        guideGroundG = 0.0f;              // el café ya estaba en el V60, o no se pesó
        guideDoseG   = guideBeansG;
      }
      break;
    default: break;
  }
  return true;
}

// Guarda el paso de pesar y pasa al siguiente
static bool guideAdvanceFromWeigh() {
  guidePendingAdvance = false;
  // Se volvió atrás y no se tocó nada: lo guardado sigue valiendo (un giro de más no borra el café)
  const bool keep = guideRevisit && guideStepSaved[static_cast<uint8_t>(guideStep)] &&
                    fabsf(rawWeightGrams - guideRevisitRaw) < 1.0f;
  if (keep) Serial.printf("[GUIA] %s sin cambios: se conserva.\n", guideStepName(guideStep));
  else if (!guideSaveStep()) return false;
  const bool fwd = !keep;
  switch (guideStep) {
    case GuideStep::Cup:     guideEnterWeigh(GuideStep::Beans, fwd);   break;
    case GuideStep::Beans:   guideEnterWeigh(GuideStep::Server, fwd);  break;
    case GuideStep::Server:  guideEnterWeigh(GuideStep::Dripper, fwd); break;
    case GuideStep::Dripper: guideEnterWeigh(GuideStep::Ground, fwd);  break;
    case GuideStep::Ground: {
      // Bloom: la báscula a 0 con el V60 y el café; los vertidos se miden desde aquí
      const float r   = rawWeightGrams;
      dripperRawGrams = r;
      setTareOffset(r);
      guideArmBrew();
      guideGoTo(GuideStep::Bloom);
      break;
    }
    default: break;
  }
  return true;
}

// ---------------------------------------------------------------------------
// Receta en la pantalla Listo: 1 clic edita la dosis, clic -> ratio, clic -> bloom, clic -> molienda,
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
// Encoder y clics
// ---------------------------------------------------------------------------
// Giro en pour-over: siguiente / anterior paso. Devuelve true si hay que abrir la medida de TDS
// (al salir del resumen con un R2 vinculado).
bool guideRotate(int dir) {
  const unsigned long now = millis();
  if ((uint32_t)(now - guideLastStepMs) < GUIDE_STEP_LOCK_MS) return false;
  registerUserOrScaleActivity();

  if (dir > 0) {
    switch (guideStep) {
      case GuideStep::Ready:
        guideRecipeDone();
        guidePrevTareOffset = softwareTareOffset;
        guideClearDose();
        traceBegin();
        guideEmptyRaw = rawWeightGrams;     // la báscula vacía: base del Server
        guideEnterWeigh(GuideStep::Cup, true);
        break;
      case GuideStep::Cup:
      case GuideStep::Beans:
      case GuideStep::Server:
      case GuideStep::Dripper:
      case GuideStep::Ground:
        // Girar guarda lo que marca la báscula, pero no al instante: el peso del objeto que se acaba de
        // dejar llega un poco después. Se guarda cuando han pasado GUIDE_SAVE_SETTLE_MS y el peso lleva
        // GUIDE_STABLE_MS quieto (sin límite: mientras se mueva, espera; girar atrás lo cancela).
        if (guidePendingAdvance) return false;
        guidePendingAdvance    = true;
        guidePendingSinceMs    = now;
        uiNeedsImmediateRedraw = true;
        return false;
      case GuideStep::Bloom:
        if (guideUndoBloomEndMs != 0 && (uint32_t)(now - guideUndoMs) < GUIDE_UNDO_KEEP_MS) {
          bloomEndMs      = guideUndoBloomEndMs;      // fue una muesca atrás sin querer
          bloomWaterG     = guideUndoBloomWaterG;
          poursAtBloomEnd = guideUndoPoursAtBloomEnd;
          Serial.println("[GUIA] Fin del bloom recuperado.");
        } else if (brewStartMs != 0) {
          bloomEndMs      = brewElapsedMs();
          bloomWaterG     = currentWeightGrams;
          poursAtBloomEnd = pourSegmenter.livePours(currentWeightGrams);
        }
        guideUndoBloomEndMs = 0;
        guideGoTo(GuideStep::Brew);
        break;
      case GuideStep::Brew:
        if (guideUndoPourEndMs != 0 && (uint32_t)(now - guideUndoMs) < GUIDE_UNDO_KEEP_MS) {
          pourEndMs   = guideUndoPourEndMs;           // fue una muesca atrás sin querer
          waterTotalG = guideUndoWaterTotalG;
          Serial.println("[GUIA] Fin de los vertidos recuperado.");
        } else if (brewStartMs != 0) {
          pourEndMs   = brewElapsedMs();
          waterTotalG = currentWeightGrams;
        }
        guideUndoPourEndMs = 0;
        guideGoTo(GuideStep::Drawdown);
        break;
      case GuideStep::Drawdown:
        guideStopAndSave(now);
        guideGoTo(GuideStep::Yield);
        break;
      case GuideStep::Yield:
        traceSave(guidePourId);
        guideGoTo(GuideStep::Summary);
        break;
      case GuideStep::Summary: {
        const bool tds = (guidePourId != 0 && r2Paired());
        guideFinish();
        guideGoTo(GuideStep::Ready);
        return tds;
      }
    }
    return false;
  }

  guidePendingAdvance = false;
  switch (guideStep) {
    case GuideStep::Ready:
      break;
    case GuideStep::Cup:
      setTareOffset(guidePrevTareOffset);
      traceStop();
      guideClearDose();
      guideGoTo(GuideStep::Ready);
      break;
    case GuideStep::Beans:   guideEnterWeigh(GuideStep::Cup, false);     break;
    case GuideStep::Server:  guideEnterWeigh(GuideStep::Beans, false);   break;
    case GuideStep::Dripper: guideEnterWeigh(GuideStep::Server, false);  break;
    case GuideStep::Ground: {
      // Café en el filtro mojado: punto de no retorno. Sacarlo no devuelve la dosis (queda pegado al
      // papel), así que no se vuelve al V60; sin café aún, sí (p. ej. para volver a mojar el filtro)
      const float coffee = rawWeightGrams - guideEntryTare[static_cast<uint8_t>(GuideStep::Ground)];
      if (coffee >= 1.0f) {
        guideShowNotice(5);
        Serial.printf("[GUIA] Giro atras ignorado: hay %.1f g de cafe en el filtro.\n", coffee);
        return false;
      }
      guideEnterWeigh(GuideStep::Dripper, false);
      break;
    }
    case GuideStep::Bloom:
      // Con el agua ya cayendo, una muesca atrás sin querer no puede tirar el café: se ignora (para
      // empezar de nuevo están los 2 clics)
      if (brewStartMs != 0) {
        guideShowNotice(4);
        Serial.println("[GUIA] Giro atras ignorado: la preparacion ya empezo (2 clics la reinician).");
        return false;
      }
      guideCancelBrew();
      guideEnterWeigh(GuideStep::Ground, false);   // el café vuelve a verse y se puede volver a pesar
      break;
    case GuideStep::Brew:
      guideUndoMs              = now;
      guideUndoBloomEndMs      = bloomEndMs;
      guideUndoBloomWaterG     = bloomWaterG;
      guideUndoPoursAtBloomEnd = poursAtBloomEnd;
      bloomEndMs = 0;
      bloomWaterG = 0.0f;
      guideGoTo(GuideStep::Bloom);
      break;
    case GuideStep::Drawdown:
      guideUndoMs          = now;
      guideUndoPourEndMs   = pourEndMs;
      guideUndoWaterTotalG = waterTotalG;
      pourEndMs = 0;
      guideGoTo(GuideStep::Brew);
      break;
    case GuideStep::Yield:
      if (brewStartMs != 0) {             // sigue contando desde el mismo inicio
        timerStartMillis   = brewStartMs;
        timerAccumulatedMs = 0;
        timerRunning       = true;
        traceEvent(TE_TIMER_START, 1, 0.0f);
      }
      yieldMeasured = false;
      guideGoTo(GuideStep::Drawdown);
      break;
    case GuideStep::Summary:
      guideGoTo(GuideStep::Yield);
      break;
  }
  return false;
}

// Tara en pour-over. En los pasos de pesar es 1 clic (y también 2); en Listo, 2 clics. En Bloom, Vertidos o
// Drawdown (solo 2 clics) vuelve a empezar los vertidos; en Yield o Resumen termina.
void guideTare() {
  const float raw = rawWeightGrams;
  guidePendingAdvance = false;
  switch (guideStep) {
    case GuideStep::Ready:
      setTareOffset(raw);
      break;
    case GuideStep::Ground:
      // Con el café ya en el V60, tarar lo borraría (y el filtro mojado no deja repetir la medida)
      if (raw - guideEntryTare[static_cast<uint8_t>(GuideStep::Ground)] >= 1.0f) {
        guideShowNotice(1);
        Serial.printf("[GUIA] Tara ignorada: hay %.1f g de cafe en el V60.\n",
                      raw - guideEntryTare[static_cast<uint8_t>(GuideStep::Ground)]);
        return;
      }
      [[fallthrough]];
    case GuideStep::Cup:
    case GuideStep::Beans:
    case GuideStep::Server:
    case GuideStep::Dripper:
      guideEntryTare[static_cast<uint8_t>(guideStep)] = raw;
      setTareOffset(raw);
      guideRevisit          = false;
      guideServerNeedsClear = false;
      break;
    case GuideStep::Bloom:
    case GuideStep::Brew:
    case GuideStep::Drawdown:
      // Volver a empezar los vertidos (con el V60 tal como está)
      guideCancelBrew();
      dripperRawGrams = raw;
      setTareOffset(raw);
      if (guideStep != GuideStep::Bloom) guideGoTo(GuideStep::Bloom);
      break;
    case GuideStep::Yield:
    case GuideStep::Summary:
      if (guideStep == GuideStep::Yield) traceSave(guidePourId);
      guideFinish();
      guideGoTo(GuideStep::Ready);
      break;
  }
  triggerLedFlash();
  Serial.printf("[GUIA] Tara en %s.\n", guideStepName(guideStep));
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

// ---------------------------------------------------------------------------
// Cada lectura de la Dot (desde processWeightSample, ~10 Hz)
// ---------------------------------------------------------------------------
void guideOnWeightSample(unsigned long ms, float raw, float net) {
  traceSample(ms, raw, net, currentFlowRateGps);

  if (fabsf(raw - guideStableRef) > GUIDE_STABLE_BAND_G || guideStableSinceMs == 0) {
    guideStableRef     = raw;
    guideStableSinceMs = ms;
  }

  if (brewMode != BrewMode::PourOver || shotPhase != ShotPhase::Idle) return;
  if (guideStep != GuideStep::Bloom && guideStep != GuideStep::Brew && guideStep != GuideStep::Drawdown) return;

  const pourseg::Event ev = pourSegmenter.add(static_cast<uint32_t>(ms), net, currentFlowRateGps);
  if (pourSegmenter.active() && currentFlowRateGps > guideCandPeakGps) guideCandPeakGps = currentFlowRateGps;
  switch (ev) {
    case pourseg::Event::PourStart:
      guideCandPeakGps = currentFlowRateGps;
      traceEvent(TE_POUR_START, 0, net);
      break;
    case pourseg::Event::PourAccepted:
    case pourseg::Event::PourMerged:
      if (guideCandPeakGps > guidePeakGps) guidePeakGps = guideCandPeakGps;
      traceEvent(ev == pourseg::Event::PourAccepted ? TE_POUR_OK : TE_POUR_MERGED, pourSegmenter.pours(), net);
      break;
    case pourseg::Event::TapRejected:
      traceEvent(TE_TAP, pourSegmenter.taps(), net);
      break;
    default: break;
  }

  // Arranque del cronómetro: el chorro ya deja agua de verdad (un toque de la tetera no)
  if (brewStartMs == 0 && guideStep != GuideStep::Drawdown) {
    if (pourSegmenter.active() && pourSegmenter.candidateGain(net) >= GUIDE_START_GAIN_G) {
      guideStartTimer(pourSegmenter.candidateStartMs());
    } else if (net >= 5.0f && currentFlowRateGps >= 0.3f) {
      guideStartTimer(ms);   // vertido muy lento que no llega al umbral del segmentador
    }
  }
}

// ---------------------------------------------------------------------------
// Servicio periódico (desde updateFlowAndAutoTimer)
// ---------------------------------------------------------------------------
void serviceGuide(unsigned long now) {
  // Giro con el peso moviéndose: guarda y avanza en cuanto se queda quieto (o pasado el máximo)
  if (guidePendingAdvance) {
    const bool settled = (uint32_t)(now - guidePendingSinceMs) >= GUIDE_SAVE_SETTLE_MS;
    const bool still   = guideStableForMs() >= GUIDE_STABLE_MS;
    if (!guideIsWeighStep(guideStep)) guidePendingAdvance = false;
    else if (settled && still)        guideAdvanceFromWeigh();
  }
  // Server: el vaso ya se quitó (la báscula vuelve a estar casi vacía)
  if (guideServerNeedsClear && guideStep == GuideStep::Server && rawWeightGrams > guideServerMaxRaw)
    guideServerMaxRaw = rawWeightGrams;
  if (guideServerNeedsClear && guideStep == GuideStep::Server &&
      ((rawWeightGrams - guideEmptyRaw) < 3.0f || (guideServerMaxRaw - rawWeightGrams) >= guideServerLeftover - 3.0f)) {
    guideServerNeedsClear  = false;
    uiNeedsImmediateRedraw = true;
  }
  if (guideNotice && (int32_t)(now - guideNoticeUntilMs) >= 0) {
    guideNotice = 0;
    uiNeedsImmediateRedraw = true;
  }

  // Yield: al quitar el V60 queda el server con la bebida. Bebida = bruto - server.
  if (guideStep == GuideStep::Yield && !yieldMeasured && brewStartMs != 0) {
    const float water   = waterTotalG;
    const float bev     = rawWeightGrams - serverRawGrams;
    const bool sane     = water > 20.0f && bev > 0.4f * water && bev <= water + 2.0f;
    if (!guideV60Removed() || !sane || fabsf(bev - guideYieldCandidate) > GUIDE_STABLE_BAND_G) {
      guideYieldCandidate = bev;
      guideYieldSinceMs   = 0;
    } else if (guideYieldSinceMs == 0) {
      guideYieldSinceMs = now;
    } else if ((uint32_t)(now - guideYieldSinceMs) >= 1500UL) {
      yieldGrams    = bev;
      yieldMeasured = true;
      traceEvent(TE_YIELD, 0, bev);
      if (guidePourId != 0 && !demoLiveActive) storeMeasuredBeverage(guidePourId, bev, water, brewDoseGrams());
      Serial.printf("[GUIA] Yield: %.1f g (agua %.1f g).\n", bev, water);
      uiNeedsImmediateRedraw = true;
    }
  }
}
