// ============================================================================
// EXTRACCIÓN: TDS (DiFluid R2), BEBIDA Y EY DE CADA POUR-OVER Y SHOT
// Pestaña del sketch: el IDE la concatena tras firmware.ino (orden alfabético).
//
// Los registros de pour-over (272 B) y de shot (148 B) no tienen sitio libre, así que estos datos van en
// una tabla aparte por historial, unida por el id del registro (un blob por tabla en la NVS).
//
// Bebida del pour-over: la Dot pesa el agua vertida; parte se queda en el café.
//   - Medida: en el paso Yield del pour-over guiado (41_guia.ino), al quitar el V60 queda en la báscula el
//     server con la bebida; el server se pesó en su paso. Cada medida afina la retención aprendida.
//   - Estimada: agua - retención (g de agua por g de café, aprendida; 2.0 al principio). EY* en pantalla.
// Espresso: la taza está en la báscula; la bebida es el peso final del shot.
// ============================================================================

// BrewExtra: en firmware.ino (los tipos de las firmas deben ir antes de los prototipos del IDE)
static BrewExtra pourExtras[MAX_SAVED_POURS];
static BrewExtra shotExtras[MAX_SAVED_SHOTS];
float pourRetentionRatio   = 2.0f;    // g de agua retenida por g de café (aprendida)

// Molino y bolsa: cada registro guarda la molienda y la bolsa con las que se hizo
float grindPour            = 1.5f;    // dial del molino para filtrado
float grindEsp             = 1.5f;    // dial del molino para espresso
float grindAero            = 4.0f;    // dial del molino para AeroPress
bool grindUpCoarser        = true;    // subir el número = más grueso
uint16_t currentBagId      = 1;       // número de bolsa que elige el usuario (1..99)
// Un número de bolsa se reutiliza con granos distintos: "Café nuevo en #N" sube su tanda. Cada registro
// guarda bagId = número + 100 × tanda; la molienda de referencia solo sale de la misma tanda y en
// pantalla o al exportar se muestra el número (bagId % 100).
static constexpr uint8_t MAX_BAG_NUMBER = 99;
static uint8_t bagBatch[MAX_BAG_NUMBER + 1] = {0};   // NVS "bag_gen"
uint16_t currentBagKey() { return static_cast<uint16_t>(currentBagId + 100U * bagBatch[currentBagId % 100]); }
static constexpr float GRIND_MIN = 0.0f, GRIND_MAX = 60.0f;
// Punto dulce personal (centro de la zona del gráfico), por perfil. Empieza en la zona SCA.
// Perfiles de gusto: 0 filtrado (V60), 1 espresso, 2 AeroPress (mismo número que BrewMode)
float sweetEyPour = 20.0f, sweetTdsPour = 1.30f, sweetEyEsp = 20.0f, sweetTdsEsp = 10.0f;
float sweetEyAero = 20.0f, sweetTdsAero = 1.30f;
static constexpr float HALF_EY = 2.0f, HALF_TDS_POUR = 0.15f, HALF_TDS_ESP = 1.5f;

void loadBrewExtras() {
  memset(pourExtras, 0, sizeof(pourExtras));
  memset(shotExtras, 0, sizeof(shotExtras));
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, true);
  if (p.getBytesLength("px2") == sizeof(pourExtras)) p.getBytes("px2", pourExtras, sizeof(pourExtras));
  grindPour      = p.getFloat("grind_f", 1.5f);
  grindEsp       = p.getFloat("grind_e", 1.5f);
  grindAero      = p.getFloat("grind_a", 4.0f);
  grindUpCoarser = p.getBool("grind_up", true);
  currentBagId   = p.getUShort("bag", 1);
  if (currentBagId < 1 || currentBagId > MAX_BAG_NUMBER) currentBagId = 1;
  if (p.getBytesLength("bag_gen") == sizeof(bagBatch)) p.getBytes("bag_gen", bagBatch, sizeof(bagBatch));
  sweetEyPour    = p.getFloat("sw_ey_f", 20.0f);
  sweetTdsPour   = p.getFloat("sw_tds_f", 1.30f);
  sweetEyEsp     = p.getFloat("sw_ey_e", 20.0f);
  sweetTdsEsp    = p.getFloat("sw_tds_e", 10.0f);
  sweetEyAero    = p.getFloat("sw_ey_a", 20.0f);
  sweetTdsAero   = p.getFloat("sw_tds_a", 1.30f);
  pourRetentionRatio = p.getFloat("ret", 2.0f);
  p.end();
  Preferences s;
  s.begin(NVS_SHOT_NAMESPACE, true);
  if (s.getBytesLength("sx2") == sizeof(shotExtras)) s.getBytes("sx2", shotExtras, sizeof(shotExtras));
  s.end();
  if (isnan(pourRetentionRatio) || pourRetentionRatio < 1.0f || pourRetentionRatio > 3.5f) pourRetentionRatio = 2.0f;
  Serial.printf("[EXTRACCION] Retencion %.2f g/g\n", pourRetentionRatio);
}

static void saveExtras(bool shot) {
  Preferences p;
  if (shot) {
    p.begin(NVS_SHOT_NAMESPACE, false);
    p.putBytes("sx2", shotExtras, sizeof(shotExtras));
  } else {
    p.begin(NVS_POUR_NAMESPACE, false);
    p.putBytes("px2", pourExtras, sizeof(pourExtras));
    p.putFloat("ret", pourRetentionRatio);
  }
  p.end();
}

// Entrada de un registro; con create, reutiliza la libre o la del id más antiguo
static BrewExtra* findExtra(bool shot, uint16_t id, bool create) {
  BrewExtra* t = shot ? shotExtras : pourExtras;
  const uint8_t n = shot ? MAX_SAVED_SHOTS : MAX_SAVED_POURS;
  for (uint8_t i = 0; i < n; i++) if (t[i].id == id && id != 0) return &t[i];
  if (!create || id == 0) return nullptr;
  uint8_t pick = 0;
  for (uint8_t i = 0; i < n; i++) {
    if (t[i].id == 0) { pick = i; break; }
    if (t[i].id < t[pick].id) pick = i;
  }
  memset(&t[pick], 0, sizeof(BrewExtra));
  t[pick].id       = id;
  t[pick].grindX10 = 0xFFFF;
  t[pick].taste    = TASTE_NONE;
  return &t[pick];
}

// Resultado de la medida del R2 (58_difluid_r2.ino)
void storeTdsResult(bool isShot, uint16_t id, uint16_t packed) {
  BrewExtra* e = findExtra(isShot, id, true);
  if (e == nullptr) return;
  e->tdsPacked = packed;
  saveExtras(isShot);
}

// ---------------------------------------------------------------------------
// Consultas para la pantalla
// ---------------------------------------------------------------------------
const PourOverRecord* findPourById(uint16_t id) {
  if (psramSavedPours == nullptr) return nullptr;
  for (uint8_t i = 0; i < savedPoursCount; i++) if (psramSavedPours[i].pourId == id) return &psramSavedPours[i];
  return nullptr;
}

// Perfil de gusto del registro: 0 filtrado (V60), 1 espresso, 2 AeroPress
uint8_t recordProfile(bool shot, uint16_t id) {
  if (shot) return 1;
  const PourOverRecord* r = findPourById(id);
  return (r != nullptr && r->method == 1) ? 2 : 0;
}

int8_t shotIndexById(uint16_t id) {
  for (uint8_t i = 0; i < savedShotsCount; i++) if (savedShots[i].shotId == id) return static_cast<int8_t>(i);
  return -1;
}

bool recordTds(bool shot, uint16_t id, float* tdsOut, uint8_t* flagsOut) {
  const BrewExtra* e = findExtra(shot, id, false);
  if (e == nullptr || e->tdsPacked == 0) return false;
  if (tdsOut) *tdsOut = tds::unpackTds(e->tdsPacked);
  if (flagsOut) *flagsOut = tds::unpackFlags(e->tdsPacked);
  return true;
}

// Bebida del pour-over: medida (true) o estimada (false)
float pourBeverageGrams(const PourOverRecord& r, bool* measured) {
  const BrewExtra* e = findExtra(false, r.pourId, false);
  if (e != nullptr && e->beverageX10 > 0) {
    if (measured) *measured = true;
    return e->beverageX10 / 10.0f;
  }
  if (measured) *measured = false;
  const float b = r.finalWeightGrams - pourRetentionRatio * r.doseGrams;
  return b > 0.0f ? b : 0.0f;
}

// EY del registro (0 si no hay TDS). estimated = la bebida del pour-over es estimada.
float recordEy(bool shot, uint16_t id, bool* estimated) {
  float v;
  if (estimated) *estimated = false;
  if (!recordTds(shot, id, &v, nullptr)) return 0.0f;
  if (shot) {
    const int8_t k = shotIndexById(id);
    return k >= 0 ? tds::eyEspresso(v, savedShots[k].yieldGrams, savedShots[k].doseGrams) : 0.0f;
  }
  const PourOverRecord* r = findPourById(id);
  if (r == nullptr || r->doseGrams <= 0.1f) return 0.0f;
  bool measured = false;
  const float bev = pourBeverageGrams(*r, &measured);
  if (estimated) *estimated = !measured;
  return v * bev / r->doseGrams;
}

// ---------------------------------------------------------------------------
// Bebida medida en el paso Yield del pour-over guiado (41_guia.ino)
// ---------------------------------------------------------------------------
void storeMeasuredBeverage(uint16_t pourId, float bev, float waterG, float doseG) {
  BrewExtra* e = findExtra(false, pourId, true);
  if (e == nullptr) return;
  e->beverageX10 = static_cast<uint16_t>(lroundf(bev * 10.0f));
  // Retención de este pour-over: afina la estimación de los que se hagan sin medir el yield
  if (doseG > 1.0f) {
    const float r = (waterG - bev) / doseG;
    if (r >= 1.0f && r <= 3.5f) pourRetentionRatio = 0.7f * pourRetentionRatio + 0.3f * r;
  }
  saveExtras(false);
  Serial.printf("[EXTRACCION] Pour-over #%u: bebida %.1f g (agua %.1f g) | retencion %.2f g/g\n",
                pourId, bev, waterG, pourRetentionRatio);
}

// ---------------------------------------------------------------------------
// Molino, bolsa, sabor y punto dulce
// ---------------------------------------------------------------------------
float& grindForMode() {
  if (brewMode == BrewMode::Espresso)  return grindEsp;
  if (brewMode == BrewMode::AeroPress) return grindAero;
  return grindPour;
}

// Giro en la receta o en el menú: la molienda del modo de 0,1 en 0,1
void nudgeGrind(int32_t delta) {
  float& g = grindForMode();
  g = constrain(roundf((g + static_cast<float>(delta) * 0.1f) * 10.0f) / 10.0f, GRIND_MIN, GRIND_MAX);
}

void saveGrindSettings() {
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putFloat("grind_f", grindPour);
  p.putFloat("grind_e", grindEsp);
  p.putFloat("grind_a", grindAero);
  p.putBool("grind_up", grindUpCoarser);
  p.putUShort("bag", currentBagId);
  p.end();
}

// Menú -> Café nuevo en #N: la bolsa con ese número ya es otro café. Su molienda de referencia vuelve a
// empezar; los registros anteriores conservan su número de bolsa.
void newBeansInCurrentBag() {
  uint8_t& b = bagBatch[currentBagId % 100];
  b = static_cast<uint8_t>(b >= 254 ? 1 : b + 1);   // 100 × 255 + 99 cabe en uint16
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putBytes("bag_gen", bagBatch, sizeof(bagBatch));
  p.end();
  Serial.printf("[EXTRACCION] Bolsa #%u: cafe nuevo (tanda %u).\n", currentBagId, b);
}

static void saveSweetSpots() {
  Preferences p;
  p.begin(NVS_POUR_NAMESPACE, false);
  p.putFloat("sw_ey_f", sweetEyPour);
  p.putFloat("sw_tds_f", sweetTdsPour);
  p.putFloat("sw_ey_e", sweetEyEsp);
  p.putFloat("sw_tds_e", sweetTdsEsp);
  p.putFloat("sw_ey_a", sweetEyAero);
  p.putFloat("sw_tds_a", sweetTdsAero);
  p.end();
}


uint32_t nowEpochOrZero();   // 75_wifi_time.ino

// Fecha y hora del café (0 = sin hora)
uint32_t recordEpoch(bool shot, uint16_t id) {
  const BrewExtra* e = findExtra(shot, id, false);
  return e ? e->brewEpoch : 0;
}

// Al guardar un pour-over o un shot real: molienda y bolsa del momento
void recordBrewContext(bool shot, uint16_t id) {
  BrewExtra* e = findExtra(shot, id, true);
  if (e == nullptr) return;
  // Café nuevo: nada de un registro anterior con el mismo número (el anillo reutiliza los ids)
  memset(e, 0, sizeof(BrewExtra));
  e->id    = id;
  e->taste = TASTE_NONE;
  const float g = shot ? grindEsp : (brewMode == BrewMode::AeroPress ? grindAero : grindPour);
  e->brewEpoch = nowEpochOrZero();
  e->grindX10 = static_cast<uint16_t>(lroundf(g * 10.0f));
  e->bagId    = currentBagKey();
  saveExtras(shot);
}

// Enviado a Beanconqueror (bit 0 de BrewExtra.flags; recordBrewContext lo limpia en cada café nuevo)
static constexpr uint8_t EXTRA_FLAG_SENT_BC = 0x01;

bool recordSentToBc(uint16_t pourId) {
  const BrewExtra* e = findExtra(false, pourId, false);
  return e != nullptr && (e->flags & EXTRA_FLAG_SENT_BC) != 0;
}

void markSentToBc(uint16_t pourId) {
  BrewExtra* e = findExtra(false, pourId, true);
  if (e == nullptr || (e->flags & EXTRA_FLAG_SENT_BC)) return;
  e->flags |= EXTRA_FLAG_SENT_BC;
  saveExtras(false);
}

bool recordTaste(bool shot, uint16_t id, int8_t* acidBitter, int8_t* strength) {
  const BrewExtra* e = findExtra(shot, id, false);
  if (e == nullptr || e->taste == TASTE_NONE) return false;
  if (acidBitter) *acidBitter = static_cast<int8_t>(e->taste & 0x0F) - 2;
  if (strength)   *strength   = static_cast<int8_t>(e->taste >> 4) - 2;
  return true;
}

// Molienda del registro (<0 = desconocida)
float recordGrind(bool shot, uint16_t id) {
  const BrewExtra* e = findExtra(shot, id, false);
  return (e == nullptr || e->grindX10 == 0xFFFF) ? -1.0f : e->grindX10 / 10.0f;
}

// Molienda del último café de la bolsa actual que gustó (equilibrado en los dos ejes), del mismo perfil
float bestGrindThisBag(uint8_t prof) {
  const bool shot = (prof == 1);
  const BrewExtra* t = shot ? shotExtras : pourExtras;
  const uint8_t n = shot ? MAX_SAVED_SHOTS : MAX_SAVED_POURS;
  uint16_t bestId = 0;
  float g = -1.0f;
  for (uint8_t i = 0; i < n; i++) {
    if (t[i].id != 0 && t[i].bagId == currentBagKey() && t[i].taste == 0x22 && t[i].grindX10 != 0xFFFF && t[i].id > bestId &&
        recordProfile(shot, t[i].id) == prof) {
      bestId = t[i].id;
      g = t[i].grindX10 / 10.0f;
    }
  }
  return g;
}

void sweetSpotFor(uint8_t prof, float* ey, float* tdsV, float* halfEy, float* halfTds) {
  if (ey)      *ey      = prof == 1 ? sweetEyEsp : (prof == 2 ? sweetEyAero : sweetEyPour);
  if (tdsV)    *tdsV    = prof == 1 ? sweetTdsEsp : (prof == 2 ? sweetTdsAero : sweetTdsPour);
  if (halfEy)  *halfEy  = HALF_EY;
  if (halfTds) *halfTds = prof == 1 ? HALF_TDS_ESP : HALF_TDS_POUR;
}

// Sugerencia para un registro con TDS y sabor
bool buildAdvice(bool shot, uint16_t id, advisor::Advice& out) {
  float v;
  int8_t ab, st;
  if (!recordTds(shot, id, &v, nullptr) || !recordTaste(shot, id, &ab, &st)) return false;
  advisor::Input in;
  in.espresso       = shot;
  in.tds            = v;
  in.ey             = recordEy(shot, id, nullptr);
  const uint8_t prof = recordProfile(shot, id);
  sweetSpotFor(prof, &in.targetEy, &in.targetTds, &in.halfEy, &in.halfTds);
  in.acidBitter     = ab;
  in.strength       = st;
  in.grind          = recordGrind(shot, id);
  in.grindUpCoarser = grindUpCoarser;
  in.english        = uiEnglish;
  in.bestGrindThisBag = bestGrindThisBag(prof);
  if (shot) {
    const int8_t k = shotIndexById(id);
    if (k >= 0 && savedShots[k].doseGrams > 0.1f) in.ratio = savedShots[k].yieldGrams / savedShots[k].doseGrams;
  } else {
    const PourOverRecord* r = findPourById(id);
    if (r != nullptr) {
      in.ratio    = r->finalRatio;
      in.hasBloom = r->hasBloom != 0;
    }
  }
  out = advisor::advise(in);
  return true;
}

static void tasteModelLearn(bool shot, uint16_t id);

// Respuesta a "¿cómo sabe?" (-2..2 en cada eje). Si gusta, mueve el punto dulce hacia ese café.
void storeTaste(bool shot, uint16_t id, int8_t acidBitter, int8_t strength) {
  BrewExtra* e = findExtra(shot, id, true);
  if (e == nullptr) return;
  e->taste = static_cast<uint8_t>(((strength + 2) << 4) | (acidBitter + 2));
  saveExtras(shot);
  float v;
  if (acidBitter == 0 && strength == 0 && recordTds(shot, id, &v, nullptr)) {
    const float ey = recordEy(shot, id, nullptr);
    if (ey > 0.0f) {
      const uint8_t prof = recordProfile(shot, id);
      if (prof == 1)      advisor::learnSweetSpot(sweetEyEsp, sweetTdsEsp, ey, v);
      else if (prof == 2) advisor::learnSweetSpot(sweetEyAero, sweetTdsAero, ey, v);
      else                advisor::learnSweetSpot(sweetEyPour, sweetTdsPour, ey, v);
      saveSweetSpots();
    }
  }
  tasteModelLearn(shot, id);   // la red neuronal aprende de esta valoración
  Serial.printf("[SABOR] %s #%u: agrio/amargo %+d, aguado/intenso %+d\n", shot ? "Shot" : "Pour", id, acidBitter, strength);
}

// ---------------------------------------------------------------------------
// Modelo de gusto (red neuronal, src/taste_model): aprende con cada valoración
// ---------------------------------------------------------------------------
// Dos redes: filtrado (V60) + espresso (la entrada "espresso" las distingue) y AeroPress aparte: es otro
// perfil (inmersión, otra molienda y otro cuerpo) y no debe mover lo aprendido del V60.
taste::Model tasteModel;
taste::Model tasteModelAero;
static const char* NVS_NN_NAMESPACE = "tmdot_nn";

taste::Model& tasteModelFor(uint8_t prof) { return prof == 2 ? tasteModelAero : tasteModel; }

// Desde "Reiniciar gusto", las valoraciones anteriores no cuentan para aprender (siguen en el historial):
// solo valen los registros con id mayor que estos (NVS "rp"/"rs" del namespace de la red)
static uint16_t tasteFromPourId = 0;
static uint16_t tasteFromShotId = 0;
static bool ratingCounts(bool shot, uint16_t id) {
  return id != 0 && id > (shot ? tasteFromShotId : tasteFromPourId);
}

static void saveTasteModel(uint8_t prof) {
  Preferences p;
  p.begin(NVS_NN_NAMESPACE, false);
  p.putBytes(prof == 2 ? "wa" : "w", &tasteModelFor(prof).weights(), sizeof(taste::Weights));
  p.end();
}

void loadTasteModel() {
  {
    Preferences p;
    p.begin(NVS_NN_NAMESPACE, true);
    tasteFromPourId = p.getUShort("rp", 0);
    tasteFromShotId = p.getUShort("rs", 0);
    p.end();
  }
  for (uint8_t prof = 0; prof <= 2; prof += 2) {
    taste::Model& m = tasteModelFor(prof);
    const char* key = (prof == 2) ? "wa" : "w";
    Preferences p;
    p.begin(NVS_NN_NAMESPACE, true);
    bool ok = false;
    if (p.getBytesLength(key) == sizeof(taste::Weights)) {
      p.getBytes(key, &m.weights(), sizeof(taste::Weights));
      ok = m.valid();
    }
    p.end();
    if (!ok) {
      const unsigned long t0 = millis();
      m.init();   // preentrenamiento con la regla (una sola vez)
      saveTasteModel(prof);
      Serial.printf("[GUSTO] Red neuronal %s nueva, preentrenada en %lu ms\n", prof == 2 ? "AeroPress" : "filtrado/espresso",
                    millis() - t0);
    }
    Serial.printf("[GUSTO] Red neuronal %s 6-8-2%s: %u valoraciones aprendidas\n", prof == 2 ? "AeroPress" : "filtrado/espresso",
                  taste::usesDsp() ? " (ESP-DSP)" : "", m.weights().samplesSeen);
  }
}

// Orden serie '#': las redes vuelven a empezar (olvidan lo aprendido)
void resetTasteModel() {
  tasteModel.init();
  saveTasteModel(0);
  tasteModelAero.init();
  saveTasteModel(2);
  Serial.println("[GUSTO] Redes neuronales reiniciadas.");
}

// Menú -> Reiniciar gusto: redes desde cero (preentrenadas con la regla), puntos dulces en la zona SCA y
// las valoraciones ya hechas dejan de contar para aprender. El historial (TDS, sabor) no se toca.
void resetTasteLearning() {
  resetTasteModel();
  tasteFromPourId = (nextPourSequenceId > 0) ? static_cast<uint16_t>(nextPourSequenceId - 1) : 0;
  tasteFromShotId = (nextShotId > 0) ? static_cast<uint16_t>(nextShotId - 1) : 0;
  Preferences p;
  p.begin(NVS_NN_NAMESPACE, false);
  p.putUShort("rp", tasteFromPourId);
  p.putUShort("rs", tasteFromShotId);
  p.end();
  sweetEyPour = 20.0f; sweetTdsPour = 1.30f;
  sweetEyEsp  = 20.0f; sweetTdsEsp  = 10.0f;
  sweetEyAero = 20.0f; sweetTdsAero = 1.30f;
  saveSweetSpots();
  Serial.printf("[GUSTO] Gusto reiniciado: cuentan las valoraciones desde pour-over #%u y shot #%u.\n",
                tasteFromPourId + 1, tasteFromShotId + 1);
}

// Menú -> Borrar historial: sin registros, sin sus datos (molienda, TDS, sabor)
void clearBrewExtras(bool shot) {
  BrewExtra* t = shot ? shotExtras : pourExtras;
  memset(t, 0, sizeof(BrewExtra) * (shot ? MAX_SAVED_SHOTS : MAX_SAVED_POURS));
  saveExtras(shot);
}

// Muestra de entrenamiento de un registro con TDS y sabor
static bool recordSample(bool shot, uint16_t id, taste::Sample& s) {
  float v;
  int8_t ab, st;
  if (!recordTds(shot, id, &v, nullptr) || !recordTaste(shot, id, &ab, &st)) return false;
  const float ey = recordEy(shot, id, nullptr);
  if (ey <= 0.0f) return false;
  s.espresso   = shot;
  s.ey         = ey;
  s.tds        = v;
  s.acidBitter = ab;
  s.strength   = st;
  if (shot) {
    const int8_t k = shotIndexById(id);
    if (k < 0 || savedShots[k].doseGrams <= 0.1f) return false;
    s.ratio = savedShots[k].yieldGrams / savedShots[k].doseGrams;
    s.bloom = false;
  } else {
    const PourOverRecord* r = findPourById(id);
    if (r == nullptr) return false;
    s.ratio = r->finalRatio;
    s.bloom = r->hasBloom != 0;
  }
  return true;
}

// Entrena la red con la valoración nueva y repasa las demás guardadas
static void tasteModelLearn(bool shot, uint16_t id) {
  taste::Sample s;
  if (!recordSample(shot, id, s)) return;
  // Repasa solo los cafés de la misma red: AeroPress con AeroPress; V60 y espresso juntos
  const bool aero = (recordProfile(shot, id) == 2);
  static taste::Sample hist[MAX_SAVED_POURS + MAX_SAVED_SHOTS];
  int nh = 0;
  for (uint8_t i = 0; i < MAX_SAVED_POURS; i++)
    if (ratingCounts(false, pourExtras[i].id) && !(!shot && pourExtras[i].id == id) &&
        (recordProfile(false, pourExtras[i].id) == 2) == aero && recordSample(false, pourExtras[i].id, hist[nh])) nh++;
  if (!aero)
    for (uint8_t i = 0; i < MAX_SAVED_SHOTS; i++)
      if (ratingCounts(true, shotExtras[i].id) && !(shot && shotExtras[i].id == id) && recordSample(true, shotExtras[i].id, hist[nh])) nh++;
  taste::Model& m = tasteModelFor(aero ? 2 : 0);
  float pab, pst;
  m.predict(s, &pab, &pst);
  const unsigned long t0 = millis();
  m.learn(s, hist, nh);
  saveTasteModel(aero ? 2 : 0);
  Serial.printf("[GUSTO] %s: prevision %+.1f/%+.1f, valoracion %+d/%+d | aprendido en %lu ms con %d cafes mas\n",
                aero ? "AeroPress" : "Filtrado/espresso", pab, pst, s.acidBitter, s.strength, millis() - t0, nh);
}

// Descripción del gusto aprendido (hasta 5 líneas de 21 caracteres)
uint8_t describeTaste(uint8_t prof, char lines[][22]) {
  const bool shot = (prof == 1);
  const taste::Model& m = tasteModelFor(prof);
  const taste::Weights& w = m.weights();
  const float ratio = shot ? espRatio : (prof == 2 ? aeroRatio : 16.0f);
  // Pista: la media de los cafés valorados de este perfil (o la zona SCA si no hay)
  float sEy = 0.0f, sT = 0.0f;
  int ns = 0;
  const BrewExtra* tb = shot ? shotExtras : pourExtras;
  const uint8_t nt = shot ? MAX_SAVED_SHOTS : MAX_SAVED_POURS;
  for (uint8_t i = 0; i < nt; i++) {
    taste::Sample smp;
    if (ratingCounts(shot, tb[i].id) && recordProfile(shot, tb[i].id) == prof && recordSample(shot, tb[i].id, smp)) {
      sEy += smp.ey; sT += smp.tds; ns++;
    }
  }
  const float hEy = ns ? sEy / ns : 20.0f, hT = ns ? sT / ns : (shot ? 10.0f : 1.30f);
  float ey, tv;
  m.sweetSpot(shot, ratio, hEy, hT, &ey, &tv);
  uint8_t n = 0;
  snprintf(lines[n++], 22, shot ? "EY %.1f%%  TDS %.1f%%" : "EY %.1f%%  TDS %.2f%%", ey, tv);
  if (w.samplesSeen == 0) {
    snprintf(lines[n++], 22, TR("AUN NO TE CONOZCO:", "NOT ENOUGH DATA YET:"));
    snprintf(lines[n++], 22, TR("PARTO DE LA ZONA SCA", "STARTING AT SCA ZONE"));
    snprintf(lines[n++], 22, TR("VALORA TUS CAFES", "RATE YOUR COFFEES"));
    return n;
  }
  snprintf(lines[n++], 22, TR("EXTRACCION %s", "EXTRACTION %s"), ey < 19.0f ? TR("BAJA", "LOW") : (ey > 21.0f ? TR("ALTA", "HIGH") : TR("MEDIA", "MEDIUM")));
  const float rel = shot ? (tv - 10.0f) / 1.5f : (tv - 1.30f) / 0.15f;
  snprintf(lines[n++], 22, TR("CUERPO %s", "BODY %s"), rel < -0.5f ? TR("LIGERO", "LIGHT") : (rel > 0.5f ? TR("INTENSO", "STRONG") : TR("MEDIO", "MEDIUM")));
  const float slope = m.bitterPerEy(shot, ey, tv, ratio);
  snprintf(lines[n++], 22, "%s", slope > 0.7f ? TR("SENSIBLE AL AMARGOR", "BITTERNESS-SENSITIVE") : (slope < 0.3f ? TR("TOLERAS EL AMARGOR", "BITTERNESS-TOLERANT") : TR("AMARGOR: NORMAL", "BITTERNESS: NORMAL")));
  return n;
}
