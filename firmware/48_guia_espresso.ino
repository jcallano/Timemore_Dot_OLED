// ============================================================================
// ESPRESSO Y AEROPRESS GUIADOS (mismo motor; los pasos de la dosis son comunes)
//   Espresso (máquina manual):
//     Receta -> Vaso dosificador -> Granos -> Vaso del molino -> Café molido -> Puck -> Taza -> Shot -> Resumen
//   AeroPress (estándar o invertida):
//     Receta -> Vaso dosificador -> Granos -> Vaso del molino -> Café molido -> Taza -> AeroPress con el café
//     -> Agua -> Infusión -> Prensado -> Bebida -> Resumen
// Mismos controles que el pour-over guiado:
//   - Al entrar en un paso de pesar la báscula se tara sola (los vasos, contra la báscula vacía).
//   - GIRAR a la derecha GUARDA lo que marca la báscula (cuando el peso está quieto) y avanza.
//   - 1 CLIC = tara. En Receta, 1 clic edita la receta. En el Shot, 1 clic arranca / corta.
//   - Granos - café molido = retención del molino; el café molido es la dosis real.
// Puntos de no retorno: el café molido en el vaso (no se vuelve atrás ni se tara); después, los pasos de la
// dosis (el café ya está en el portafiltro o en la AeroPress); con el agua ya en la AeroPress, la AeroPress.
// Con el shot en marcha, girar no hace nada y 2 clics cortan (no cancelan).
// Se recuerdan los pesos del vaso dosificador, del vaso del molino y de las tazas (una para espresso y otra
// para AeroPress): un vaso distinto avisa una vez (girar otra vez lo confirma). Sin taza no se sigue.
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

static constexpr float ESPG_CUP_MIN_G     = 10.0f;   // menos que esto no es una taza
static constexpr float ESPG_BREWER_MIN_G  = 50.0f;   // menos que esto no es una AeroPress
static constexpr float ESPG_VESSEL_TOL_G  = 2.0f;    // un vaso conocido pesa lo mismo +- esto
static constexpr uint8_t ESPG_RET_N       = 10;
static constexpr uint8_t ESPG_STEPS       = 16;
static constexpr uint16_t AERO_STEEP_MIN_S = 10;
static constexpr uint16_t AERO_STEEP_MAX_S = 600;

float espgEmptyRaw   = 0.0f;   // bruto con la báscula vacía (al salir de Receta): tara de los vasos
float espgPrevTare   = 0.0f;   // tara de antes de empezar (al volver a Receta)
float espgDoserG     = 0.0f;
float espgBeansG     = 0.0f;
float espgGrinderG   = 0.0f;
float espgGroundG    = 0.0f;
float espgCupG       = 0.0f;
uint16_t espgShotId  = 0;      // shot guardado (0 = no se guardó)
static float espgEntryTare[ESPG_STEPS];
static bool espgSaved[ESPG_STEPS];
static bool espgEntryValid[ESPG_STEPS];
bool espgPending     = false;  // se giró: guarda y avanza cuando el peso está quieto
static unsigned long espgPendingSinceMs = 0;
static bool espgRevisit = false;
static float espgRevisitRaw = 0.0f;
// Avisos: 1 café guardado (no se tara), 2 falta la taza, 3 quita el dosificador, 4 quita la taza (AeroPress
// invertida), 5 café molido (no hay vuelta atrás), 6 sin vuelta atrás, 7 falta la AeroPress, 8 aún no hay
// agua, 9 ya hay agua (no se vuelve), 10 otro vaso, 11 dosis rara, 12 otra taza
uint8_t espgNotice   = 0;
static unsigned long espgNoticeUntilMs = 0;
uint8_t espgWarn     = 0;      // aviso que pide confirmar girando otra vez (10, 11, 12)
static bool espgWarnAck = false;
static float espgWarnRaw = 0.0f;
static bool espgNeedsClear = false;   // queda algo de antes en la báscula (dosificador o taza)
static float espgLeftover  = 0.0f;
static float espgMaxRaw    = 0.0f;
float espgKnownDoser = 0.0f, espgKnownGrinder = 0.0f, espgKnownCup = 0.0f, espgKnownCupA = 0.0f;
static int16_t espgRet[ESPG_RET_N];   // retenciones de los últimos cafés (x10), de todos los métodos
static uint8_t espgRetN = 0;
static unsigned long espgLastStepMs = 0;
int8_t espgRecipeField = -1;   // -1 sin editar; espresso: 0 dosis, 1 ratio, 2 tiempo, 3 molienda;
                               // AeroPress: 0 dosis, 1 ratio, 2 infusión, 3 agua °C, 4 molienda, 5 método

// AeroPress en curso
float aeroCupRaw          = 0.0f;   // bruto con la taza vacía (para la bebida)
float aeroBrewerRaw       = 0.0f;   // bruto con la AeroPress y el café (tara del agua)
float aeroWaterG          = 0.0f;   // agua marcada al girar en Agua
unsigned long aeroStartMs = 0;      // primer agua (0 = aún no)
uint32_t aeroSteepEndMs   = 0;      // ms desde el inicio en que empezó a prensar (0 = aún no)
float aeroYieldG          = 0.0f;
bool aeroYieldMeasured    = false;
uint16_t aeroPourId       = 0;      // guardado al acabar de prensar (0 = no se guardó)
static bool aeroSteepAlerted = false;
static float aeroYieldCand   = 0.0f;
static unsigned long aeroYieldSinceMs = 0;
static unsigned long aeroWaterCandMs = 0;   // el peso empezó a subir (¿agua o un golpe?)
static float aeroWaterCandW = 0.0f;

bool espgIsAero() { return brewMode == BrewMode::AeroPress; }

// Guiado en uso: AeroPress, o espresso sin la cafetera conectada por el puente
bool espgActive() {
  if (brewMode == BrewMode::AeroPress) return true;
  return brewMode == BrewMode::Espresso && !(bookooBridgeEnabled && bookooMachineConnected);
}

// Dosis de la receta del modo
float espgRecipeDose() { return espgIsAero() ? aeroDoseGrams : espDoseGrams; }

// Dosis medida (café molido o, si no, granos); 0 = la de la receta
float espgDoseGrams() {
  if (!espgActive()) return 0.0f;
  if (espgGroundG > 0.0f) return espgGroundG;
  return espgBeansG;
}
float aeroDoseNow()        { return espgDoseGrams() > 0.1f ? espgDoseGrams() : aeroDoseGrams; }
float aeroTargetWaterG()   { return aeroDoseNow() * aeroRatio; }

uint32_t aeroElapsedMs() {
  if (aeroStartMs == 0) return 0;
  return timerRunning ? (millis() - timerStartMillis) + timerAccumulatedMs : timerAccumulatedMs;
}

uint8_t espgRetentionAvg(float* avg) {
  float s = 0.0f;
  uint8_t n = 0;
  for (uint8_t i = 0; i < espgRetN; i++) {
    const float r = espgRet[i] / 10.0f;
    if (fabsf(r) > 3.0f) continue;
    s += r;
    n++;
  }
  if (n && avg) *avg = s / n;
  return n;
}

float espgBeansTargetGrams() {
  float r = 0.0f;
  if (espgRetentionAvg(&r) && r > 0.0f) return espgRecipeDose() + r;
  return espgRecipeDose();
}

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

// Número del paso en pantalla y total ("3/8", "7/11")
uint8_t espgStepNumber(EspStep s) {
  const uint8_t v = static_cast<uint8_t>(s);
  if (v >= static_cast<uint8_t>(EspStep::AeroCup)) return static_cast<uint8_t>(v - 4);   // AeroCup = 5
  return v;
}
uint8_t espgStepTotal() { return espgIsAero() ? 11 : 8; }

bool espgIsWeighStep(EspStep s) {
  return s == EspStep::DoserCup || s == EspStep::Beans || s == EspStep::GrinderCup || s == EspStep::Ground ||
         s == EspStep::Cup || s == EspStep::AeroCup || s == EspStep::AeroBrewer;
}

// ---------------------------------------------------------------------------
// NVS: pesos de los vasos, retenciones y receta de la AeroPress
// ---------------------------------------------------------------------------
static float espgSaneWeight(float v) { return (isnan(v) || v < 0.0f || v > 2000.0f) ? 0.0f : v; }

void loadEspGuide() {
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, true);
  espgKnownDoser   = espgSaneWeight(p.getFloat("v_dos", 0.0f));
  espgKnownGrinder = espgSaneWeight(p.getFloat("v_mol", 0.0f));
  espgKnownCup     = espgSaneWeight(p.getFloat("v_taza", 0.0f));
  espgKnownCupA    = espgSaneWeight(p.getFloat("v_tazaA", 0.0f));
  espgRetN = 0;
  if (p.getBytesLength("e_ret") == sizeof(espgRet)) {
    p.getBytes("e_ret", espgRet, sizeof(espgRet));
    espgRetN = p.getUChar("e_retn", 0);
    if (espgRetN > ESPG_RET_N) espgRetN = 0;
  }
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

static void espgRememberVessel(float& known, const char* key, float g) {
  if (fabsf(known - g) < 0.2f) return;
  known = g;
  if (demoLiveActive) return;   // báscula simulada: solo en RAM
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putFloat(key, g);
  p.end();
}

static void espgRememberRetention(float r) {
  if (espgRetN == ESPG_RET_N) {
    memmove(espgRet, espgRet + 1, sizeof(int16_t) * (ESPG_RET_N - 1));
    espgRetN--;
  }
  espgRet[espgRetN++] = static_cast<int16_t>(lroundf(r * 10.0f));
  if (demoLiveActive) return;
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putBytes("e_ret", espgRet, sizeof(espgRet));
  p.putUChar("e_retn", espgRetN);
  p.end();
}

void clearPourGrinderRetention();   // 41_guia.ino

// Menú -> Borrar retención: el molino vuelve a empezar su media en todos los métodos (pour-over por un
// lado; espresso y AeroPress por otro). Los granos objetivo vuelven a ser la dosis de la receta.
void clearGrinderRetention() {
  espgRetN = 0;
  memset(espgRet, 0, sizeof(espgRet));
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putBytes("e_ret", espgRet, sizeof(espgRet));
  p.putUChar("e_retn", 0);
  p.end();
  clearPourGrinderRetention();
  Serial.println("[MOLINO] Retencion media borrada (todos los metodos).");
}

// ---------------------------------------------------------------------------
// Pasos
// ---------------------------------------------------------------------------
static void aeroClear() {
  aeroCupRaw = aeroBrewerRaw = aeroWaterG = aeroYieldG = 0.0f;
  aeroStartMs       = 0;
  aeroSteepEndMs    = 0;
  aeroYieldMeasured = false;
  aeroPourId        = 0;
  aeroSteepAlerted  = false;
  aeroWaterCandMs   = 0;
  aeroYieldSinceMs  = 0;
}

static void espgClearDose() {
  espgDoserG = espgBeansG = espgGrinderG = espgGroundG = espgCupG = 0.0f;
  espgShotId = 0;
  memset(espgSaved, 0, sizeof(espgSaved));
  memset(espgEntryValid, 0, sizeof(espgEntryValid));
  aeroClear();
}

static void espgGoTo(EspStep s) {
  espStep          = s;
  espgPending      = false;
  espgWarn         = 0;
  espgWarnAck      = false;
  espgLastStepMs   = millis();
  triggerLedFlash();
  uiNeedsImmediateRedraw = true;
  Serial.printf("[ESPG] Paso: %s\n", espgStepName(s));
}

static void espgShowNotice(uint8_t code) {
  espgNotice             = code;
  espgNoticeUntilMs      = millis() + 2500UL;
  uiNeedsImmediateRedraw = true;
}

// Entrar en un paso de pesar: hacia delante, los vasos se taran contra la báscula vacía y el resto con lo
// que hay; hacia atrás, la tara que tenía al entrar la primera vez
static void espgEnterWeigh(EspStep s, bool forward) {
  const uint8_t k = static_cast<uint8_t>(s);
  if (!espgEntryValid[k]) forward = true;
  espgEntryValid[k] = true;
  // AeroPress invertida: va sola sobre la báscula (la taza se quita); estándar: encima de la taza
  const bool onEmpty = s == EspStep::DoserCup || s == EspStep::GrinderCup || s == EspStep::Cup ||
                       s == EspStep::AeroCup || (s == EspStep::AeroBrewer && aeroInverted);
  float tare;
  if (!forward)     tare = espgEntryTare[k];
  else if (onEmpty) tare = espgEmptyRaw;
  else              tare = rawWeightGrams;
  espgEntryTare[k] = tare;
  setTareOffset(tare);
  espgRevisit    = !forward;
  espgRevisitRaw = rawWeightGrams;
  // Si sigue lo de antes en la báscula (el dosificador, o la taza en la invertida), primero hay que quitarlo
  espgNeedsClear = forward && (s == EspStep::GrinderCup || s == EspStep::AeroCup ||
                               (s == EspStep::AeroBrewer && aeroInverted)) &&
                   (rawWeightGrams - espgEmptyRaw) >= 5.0f;
  espgLeftover   = rawWeightGrams - espgEmptyRaw;
  espgMaxRaw     = rawWeightGrams;
  espgGoTo(s);
}

// Un vaso que no pesa lo de siempre: avisa una vez (girar otra vez lo confirma)
static bool espgVesselOdd(float known, float g) {
  return known > 0.0f && fabsf(g - known) > ESPG_VESSEL_TOL_G;
}

static bool espgWarnOnce(uint8_t code) {
  if (espgWarnAck) return false;   // ya avisado: se confirma
  espgWarn    = code;
  espgWarnAck = true;
  espgWarnRaw = rawWeightGrams;
  uiNeedsImmediateRedraw = true;
  Serial.printf("[ESPG] Aviso %u: gira otra vez para confirmar.\n", code);
  return true;
}

// Guarda lo que marca la báscula en el paso actual. false = no avanza (falta algo o hay que confirmar).
static bool espgSaveStep() {
  const float raw = rawWeightGrams;
  const float net = raw - softwareTareOffset;
  const bool has  = net >= 1.0f && net <= 2000.0f;
  const float g   = roundf(net * 10.0f) / 10.0f;
  const float rd  = espgRecipeDose();
  switch (espStep) {
    case EspStep::DoserCup:
      if (has && espgVesselOdd(espgKnownDoser, g) && espgWarnOnce(10)) return false;
      espgDoserG = has ? g : 0.0f;
      if (has) { espgRememberVessel(espgKnownDoser, "v_dos", g); Serial.printf("[ESPG] Dosificador: %.1f g.\n", g); }
      break;
    case EspStep::Beans:
      if (has && (g > rd * 1.5f || g < rd * 0.6f) && espgWarnOnce(11)) return false;
      espgBeansG = (has && g <= 100.0f) ? g : 0.0f;
      if (espgBeansG > 0.0f) Serial.printf("[ESPG] Granos: %.1f g.\n", espgBeansG);
      break;
    case EspStep::GrinderCup:
      if (espgNeedsClear) { espgShowNotice(3); return false; }
      if (has && espgVesselOdd(espgKnownGrinder, g) && espgWarnOnce(10)) return false;
      espgGrinderG = has ? g : 0.0f;
      if (has) { espgRememberVessel(espgKnownGrinder, "v_mol", g); Serial.printf("[ESPG] Vaso del molino: %.1f g.\n", g); }
      break;
    case EspStep::Ground:
      espgGroundG = (has && g <= 100.0f) ? g : 0.0f;
      if (espgGroundG > 0.0f && espgBeansG > 0.0f) {
        espgRememberRetention(espgBeansG - espgGroundG);
        Serial.printf("[ESPG] Cafe molido: %.1f g (retencion %+.1f g).\n", espgGroundG, espgBeansG - espgGroundG);
      } else if (espgGroundG > 0.0f) {
        Serial.printf("[ESPG] Cafe molido: %.1f g.\n", espgGroundG);
      }
      break;
    case EspStep::Cup:
    case EspStep::AeroCup: {
      const bool aero = (espStep == EspStep::AeroCup);
      if (aero && espgNeedsClear) { espgShowNotice(13); return false; }   // sigue el vaso del molino
      if (!has || g < ESPG_CUP_MIN_G) { espgShowNotice(2); return false; }
      // El vaso del molino (vacío o con el café) no es la taza
      if (espgKnownGrinder > 0.0f && (fabsf(g - espgKnownGrinder) <= ESPG_VESSEL_TOL_G ||
                                      fabsf(g - espgKnownGrinder - espgGroundG) <= ESPG_VESSEL_TOL_G)) {
        espgShowNotice(13);
        return false;
      }
      float& known = aero ? espgKnownCupA : espgKnownCup;
      if (espgVesselOdd(known, g) && espgWarnOnce(12)) return false;
      espgCupG = g;
      espgRememberVessel(known, aero ? "v_tazaA" : "v_taza", g);
      if (aero) aeroCupRaw = raw;
      Serial.printf("[ESPG] Taza: %.1f g.\n", g);
      break;
    }
    case EspStep::AeroBrewer:
      if (espgNeedsClear) { espgShowNotice(4); return false; }
      if (!has || g < ESPG_BREWER_MIN_G) { espgShowNotice(7); return false; }
      aeroBrewerRaw = raw;
      Serial.printf("[ESPG] AeroPress con el cafe: %.1f g (%s).\n", g, aeroInverted ? "invertida" : "estandar");
      break;
    default: break;
  }
  espgSaved[static_cast<uint8_t>(espStep)] = true;
  return true;
}

// AeroPress lista: tara con ella y el café; el cronómetro espera al primer agua
static void aeroArmWater() {
  setTareOffset(rawWeightGrams);
  timerRunning       = false;
  timerAccumulatedMs = 0;
  resetLivePourRecording();
  aeroStartMs       = 0;
  aeroSteepEndMs    = 0;
  aeroWaterG        = 0.0f;
  aeroSteepAlerted  = false;
  aeroWaterCandMs   = 0;
  espgGoTo(EspStep::AeroWater);
}

static void espgAdvanceFromWeigh() {
  espgPending = false;
  const bool keep = espgRevisit && espgSaved[static_cast<uint8_t>(espStep)] &&
                    fabsf(rawWeightGrams - espgRevisitRaw) < 1.0f;
  if (keep) Serial.printf("[ESPG] %s sin cambios: se conserva.\n", espgStepName(espStep));
  else if (!espgSaveStep()) return;
  const bool fwd = !keep;
  switch (espStep) {
    case EspStep::DoserCup:   espgEnterWeigh(EspStep::Beans, fwd);      break;
    case EspStep::Beans:      espgEnterWeigh(EspStep::GrinderCup, fwd); break;
    case EspStep::GrinderCup: espgEnterWeigh(EspStep::Ground, fwd);     break;
    case EspStep::Ground:
      if (espgIsAero()) espgEnterWeigh(EspStep::AeroCup, true);
      else              espgGoTo(EspStep::Puck);
      break;
    case EspStep::Cup:
      // La taza puesta: tara con ella y el shot queda armado (1 clic, o la primera gota sostenida)
      setTareOffset(rawWeightGrams);
      espressoArmShot();
      espgGoTo(EspStep::Shot);
      break;
    case EspStep::AeroCup:    espgEnterWeigh(EspStep::AeroBrewer, fwd); break;
    case EspStep::AeroBrewer: aeroArmWater();                           break;
    default: break;
  }
}

// Tiempos de la AeroPress en la tabla de los pour-overs: pourEndDs = fin de la infusión, taps = invertida
static void aeroStoreTiming(uint16_t id) {
  if (id == 0 || demoLiveActive) return;
  uint8_t pick = 0;
  for (uint8_t i = 0; i < MAX_SAVED_POURS; i++) {
    if (guideTimings[i].id == id) { pick = i; break; }
    if (guideTimings[i].id < guideTimings[pick].id) pick = i;
  }
  GuideTiming& g = guideTimings[pick];
  memset(&g, 0, sizeof(g));
  g.id         = id;
  g.pourEndDs  = static_cast<uint16_t>(aeroSteepEndMs / 100UL);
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

// Acabó de prensar: para el cronómetro y guarda la AeroPress
static void aeroStopAndSave(unsigned long now) {
  aeroPourId = 0;
  if (aeroStartMs == 0) return;
  if (timerRunning) {
    timerAccumulatedMs = now - aeroStartMs;
    timerRunning       = false;
  }
  if (aeroSteepEndMs == 0 || aeroSteepEndMs > timerAccumulatedMs) aeroSteepEndMs = timerAccumulatedMs;
  currentPourPulsesCount = 1;
  recordBloomOverride    = 0;
  recordWaterOverride    = aeroWaterG;
  recordDoseOverride     = aeroDoseNow();
  recordMethod           = 1;
  const bool ok          = finalizeAndSaveCurrentPourOver(timerAccumulatedMs);
  recordBloomOverride    = -1;
  recordWaterOverride    = -1.0f;
  recordDoseOverride     = -1.0f;
  recordMethod           = 0;
  pourSavedBannerUntilMs = 0;   // el resumen se ve en su paso
  aeroPourId = ok ? lastSavedPourId : 0;
  if (ok) aeroStoreTiming(aeroPourId);
  Serial.printf("[AERO] %s: agua %.1f g, infusion %.0f s, prensado %.0f s, total %.0f s.\n",
                ok ? "Guardada" : "No guardada", aeroWaterG, aeroSteepEndMs / 1000.0f,
                (timerAccumulatedMs - aeroSteepEndMs) / 1000.0f, timerAccumulatedMs / 1000.0f);
}

static void espgFinish() {
  setTareOffset(espgPrevTare);
  timerRunning       = false;
  timerAccumulatedMs = 0;
  espgClearDose();
}

// Shot guardado (o descartado por corto) desde serviceEspressoShot
void espgOnShotStored(bool saved) {
  if (!espgActive() || espStep != EspStep::Shot) return;
  if (!saved) {
    // Arranque sin querer o shot de menos de 3 s: se vuelve a armar
    Serial.println("[ESPG] Shot descartado: vuelve a estar armado.");
    setTareOffset(rawWeightGrams);
    espressoArmShot();
    return;
  }
  espgShotId             = lastSavedShotId;
  pourSavedBannerUntilMs = 0;   // el resumen se ve en su paso
  espgGoTo(EspStep::Summary);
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
// Encoder y clics
// ---------------------------------------------------------------------------
// Giro. Devuelve true si hay que abrir la medida de TDS (al salir del resumen con un R2 vinculado).
bool espgRotate(int dir) {
  const unsigned long now = millis();
  if ((uint32_t)(now - espgLastStepMs) < 350UL) return false;
  registerUserOrScaleActivity();

  if (dir > 0) {
    switch (espStep) {
      case EspStep::Recipe:
        espgRecipeDone();
        espgPrevTare = softwareTareOffset;
        espgClearDose();
        espgEmptyRaw = rawWeightGrams;
        espgEnterWeigh(EspStep::DoserCup, true);
        break;
      case EspStep::DoserCup:
      case EspStep::Beans:
      case EspStep::GrinderCup:
      case EspStep::Ground:
      case EspStep::Cup:
      case EspStep::AeroCup:
      case EspStep::AeroBrewer:
        if (espgPending) return false;
        espgPending        = true;
        espgPendingSinceMs = now;
        uiNeedsImmediateRedraw = true;
        break;
      case EspStep::Puck:
        espgEnterWeigh(EspStep::Cup, true);
        break;
      case EspStep::Shot:
        break;   // el shot se arranca y se corta con clic (o la primera gota); girar no hace nada
      case EspStep::AeroWater:
        if (aeroStartMs == 0) { espgShowNotice(8); return false; }   // aún no hay agua
        aeroWaterG = currentWeightGrams;
        Serial.printf("[AERO] Agua: %.1f g.\n", aeroWaterG);
        espgGoTo(EspStep::AeroSteep);
        break;
      case EspStep::AeroSteep:
        aeroSteepEndMs = aeroElapsedMs();
        espgGoTo(EspStep::AeroPlunge);
        break;
      case EspStep::AeroPlunge:
        aeroStopAndSave(now);
        aeroYieldMeasured = false;
        aeroYieldSinceMs  = 0;
        espgGoTo(EspStep::AeroYield);
        break;
      case EspStep::AeroYield:
        espgGoTo(EspStep::AeroSummary);
        break;
      case EspStep::Summary:
      case EspStep::AeroSummary: {
        const uint16_t id = (espStep == EspStep::Summary) ? espgShotId : aeroPourId;
        const bool tds = (id != 0 && r2Paired());
        espgFinish();
        espgGoTo(EspStep::Recipe);
        return tds;
      }
    }
    return false;
  }

  espgPending = false;
  switch (espStep) {
    case EspStep::Recipe:
      break;
    case EspStep::DoserCup:
      setTareOffset(espgPrevTare);
      espgClearDose();
      espgGoTo(EspStep::Recipe);
      break;
    case EspStep::Beans:      espgEnterWeigh(EspStep::DoserCup, false);   break;
    case EspStep::GrinderCup: espgEnterWeigh(EspStep::Beans, false);      break;
    case EspStep::Ground: {
      // Café molido en el vaso: punto de no retorno (no se puede volver a moler)
      const float coffee = rawWeightGrams - espgEntryTare[static_cast<uint8_t>(EspStep::Ground)];
      if (coffee >= 1.0f) {
        espgShowNotice(5);
        Serial.printf("[ESPG] Giro atras ignorado: hay %.1f g de cafe molido.\n", coffee);
        return false;
      }
      espgEnterWeigh(EspStep::GrinderCup, false);
      break;
    }
    case EspStep::Puck:
    case EspStep::AeroCup:
      espgShowNotice(6);   // el café molido ya se pesó y salió del vaso del molino
      Serial.println("[ESPG] Giro atras ignorado: el cafe molido ya esta pesado.");
      break;
    case EspStep::Cup:
      espgGoTo(EspStep::Puck);
      break;
    case EspStep::Shot:
      if (shotPhase != ShotPhase::Idle) {
        Serial.println("[ESPG] Giro atras ignorado: el shot esta en marcha.");
        return false;
      }
      espressoDisarm();
      espgEnterWeigh(EspStep::Cup, false);
      break;
    case EspStep::AeroBrewer:
      espgEnterWeigh(EspStep::AeroCup, false);
      break;
    case EspStep::AeroWater:
      if (aeroStartMs != 0) {   // con agua ya no se vuelve a pesar la AeroPress
        espgShowNotice(9);
        Serial.println("[AERO] Giro atras ignorado: ya hay agua.");
        return false;
      }
      espgEnterWeigh(EspStep::AeroBrewer, false);
      break;
    case EspStep::AeroSteep:
      espgGoTo(EspStep::AeroWater);    // se vuelve a marcar el agua al girar
      break;
    case EspStep::AeroPlunge:
      aeroSteepEndMs = 0;
      espgGoTo(EspStep::AeroSteep);
      break;
    case EspStep::Summary:
    case EspStep::AeroYield:
    case EspStep::AeroSummary:
      break;   // ya está guardado
  }
  return false;
}

// Tara del paso (1 clic en los pasos de pesar)
static void espgTare() {
  const float raw = rawWeightGrams;
  espgPending = false;
  if (espStep == EspStep::Ground && raw - espgEntryTare[static_cast<uint8_t>(EspStep::Ground)] >= 1.0f) {
    espgShowNotice(1);   // tarar borraría el café molido, que no se puede volver a pesar
    Serial.println("[ESPG] Tara ignorada: hay cafe molido en el vaso.");
    return;
  }
  espgEntryTare[static_cast<uint8_t>(espStep)] = raw;
  setTareOffset(raw);
  espgRevisit    = false;
  espgNeedsClear = false;
  espgWarn       = 0;
  espgWarnAck    = false;
  triggerLedFlash();
  Serial.printf("[ESPG] Tara en %s.\n", espgStepName(espStep));
}

void espgClick() {
  switch (espStep) {
    case EspStep::Recipe:
      if (currentScreenView == 0) espgRecipeClick();
      break;
    case EspStep::Shot:
      espressoClick();   // arranca / corta
      break;
    case EspStep::AeroWater:
      if (aeroStartMs == 0) { setTareOffset(rawWeightGrams); triggerLedFlash(); }   // antes del agua: tara
      break;
    default:
      if (espgIsWeighStep(espStep)) espgTare();
      break;
  }
}

// 2 clics (con el shot parado; en marcha cortan, ver tareAndResetStopwatch)
void espgDoubleClick() {
  switch (espStep) {
    case EspStep::Recipe:
      if (espgRecipeEditing()) espgRecipeDone();
      else                     setTareOffset(rawWeightGrams);
      break;
    case EspStep::Shot:
      setTareOffset(rawWeightGrams);   // tara de nuevo con la taza y sigue armado
      espressoArmShot();
      break;
    case EspStep::Summary:
    case EspStep::AeroSummary:
    case EspStep::AeroYield:
      espgFinish();
      espgGoTo(EspStep::Recipe);
      break;
    case EspStep::AeroWater:
      if (aeroStartMs == 0) setTareOffset(rawWeightGrams);
      break;
    case EspStep::Puck:
    case EspStep::AeroSteep:
    case EspStep::AeroPlunge:
      break;   // con el café o el agua dentro, 2 clics no hacen nada
    default:
      if (espgIsWeighStep(espStep)) espgTare();
      break;
  }
}

// ---------------------------------------------------------------------------
// Servicio periódico (desde updateFlowAndAutoTimer)
// ---------------------------------------------------------------------------
static void serviceAero(unsigned long now) {
  // Agua: el cronómetro arranca con el primer agua que sigue subiendo 1 s (un golpe a la AeroPress, que
  // sube y vuelve, no); el inicio es cuando empezó a subir
  if (espStep == EspStep::AeroWater && aeroStartMs == 0 && (now - lastTareCommandMs) >= 300UL) {
    const float w = currentWeightGrams;
    if (w < 1.0f) {
      aeroWaterCandMs = 0;
    } else if (aeroWaterCandMs == 0) {
      aeroWaterCandMs = now;
      aeroWaterCandW  = w;
    } else if ((now - aeroWaterCandMs) >= 1000UL && w >= 3.0f && w >= aeroWaterCandW + 1.0f) {
      aeroStartMs = aeroWaterCandMs - 300UL;   // ~1 g antes de que se notara
    } else if ((now - aeroWaterCandMs) >= 2500UL && w < aeroWaterCandW + 1.0f) {
      aeroWaterCandMs = 0;   // no sube: era un golpe o algo apoyado; si sigue, se vuelve a mirar
    }
  }
  if (espStep == EspStep::AeroWater && aeroStartMs != 0 && !timerRunning && aeroWaterG == 0.0f) {
    timerStartMillis   = aeroStartMs;
    timerAccumulatedMs = 0;
    timerRunning       = true;
    lastLiveSampleMs   = 0;
    uiNeedsImmediateRedraw = true;
    Serial.println("[AERO] Cronometro en marcha (primer agua).");
  }
  // Infusión: aviso al llegar al tiempo de la receta
  if (espStep == EspStep::AeroSteep && !aeroSteepAlerted && aeroElapsedMs() >= aeroSteepSec * 1000UL) {
    aeroSteepAlerted = true;
    triggerLedFlash();
    uiNeedsImmediateRedraw = true;
    Serial.println("[AERO] Fin de la infusion: a prensar.");
  }
  // Bebida: la taza sola con el café (sin la AeroPress encima). Bebida = bruto - taza vacía.
  if (espStep == EspStep::AeroYield && !aeroYieldMeasured && aeroStartMs != 0) {
    const float water = aeroWaterG;
    const float bev   = rawWeightGrams - aeroCupRaw;
    const bool sane   = water > 20.0f && bev > 0.4f * water && bev <= water + 2.0f;
    if (!sane || fabsf(bev - aeroYieldCand) > 0.3f) {
      aeroYieldCand    = bev;
      aeroYieldSinceMs = 0;
    } else if (aeroYieldSinceMs == 0) {
      aeroYieldSinceMs = now;
    } else if ((uint32_t)(now - aeroYieldSinceMs) >= 1500UL) {
      aeroYieldG        = bev;
      aeroYieldMeasured = true;
      if (aeroPourId != 0 && !demoLiveActive) storeMeasuredBeverage(aeroPourId, bev, water, aeroDoseNow());
      Serial.printf("[AERO] Bebida: %.1f g (agua %.1f g).\n", bev, water);
      uiNeedsImmediateRedraw = true;
    }
  }
}

void serviceEspGuide(unsigned long now) {
  if (!espgActive()) return;
  if (espgPending) {
    const bool settled = (uint32_t)(now - espgPendingSinceMs) >= 600UL;
    const bool still   = guideStableForMs() >= 700UL;
    if (!espgIsWeighStep(espStep)) espgPending = false;
    else if (settled && still)     espgAdvanceFromWeigh();
  }
  // Aviso de vaso o dosis: si el peso cambia, se vuelve a comprobar desde cero
  if (espgWarn && fabsf(rawWeightGrams - espgWarnRaw) > 1.0f) {
    espgWarn    = 0;
    espgWarnAck = false;
    uiNeedsImmediateRedraw = true;
  }
  // Lo de antes (dosificador o taza) ya se quitó
  if (espgNeedsClear && (espStep == EspStep::GrinderCup || espStep == EspStep::AeroBrewer || espStep == EspStep::AeroCup)) {
    if (rawWeightGrams > espgMaxRaw) espgMaxRaw = rawWeightGrams;
    const bool knownGrinderAlone = espStep == EspStep::GrinderCup && espgKnownGrinder > 0.0f &&
                                   fabsf(rawWeightGrams - espgEmptyRaw - espgKnownGrinder) <= ESPG_VESSEL_TOL_G;
    if ((rawWeightGrams - espgEmptyRaw) < 3.0f || (espgMaxRaw - rawWeightGrams) >= espgLeftover - 3.0f ||
        knownGrinderAlone) {
      espgNeedsClear = false;
      uiNeedsImmediateRedraw = true;
    }
  }
  if (espgNotice && (int32_t)(now - espgNoticeUntilMs) >= 0) {
    espgNotice = 0;
    uiNeedsImmediateRedraw = true;
  }
  if (espgIsAero()) serviceAero(now);
}

// Vuelta a Receta sin tocar la tara (al cambiar de modo)
void espgReset() {
  espgClearDose();
  espgPending     = false;
  espgRecipeField = -1;
  espStep         = EspStep::Recipe;
}
