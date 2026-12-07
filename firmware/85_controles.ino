// ============================================================================
// INTERFAZ: CONTROLES
// Encoder (giro con histéresis), multiclic, botón BOOT y órdenes por el monitor serie.
// Pestaña del sketch: el IDE la concatena tras firmware.ino (orden alfabético).
// Tipos, constantes y variables globales compartidas están en la pestaña principal.
// ============================================================================

// ============================================================================
// LECTURA DEL ENCODER ROTATORIO (GPIO 10/11/12), BOTÓN BOOT (GPIO 0) Y SERIE
// ============================================================================
// Controles por clics del botón (Encoder SW GPIO 12 y Botón BOOT GPIO 0), en el pesaje:
// - Girar:    pour-over -> siguiente / anterior paso (en los pasos de pesar, girar guarda el peso);
//             espresso -> cambiar de vista
// - 1 Click:  pour-over -> en Listo edita la receta; en los pasos de pesar, TARA. Espresso -> shot
// - 2 Clicks: TARA (pour-over: la del paso actual, sin perder el server)
// - Pulsación larga (0,6 s): cambiar de vista
// - 3 Clicks: Abrir / Cerrar el Menú de Configuración
void tareAndResetStopwatch() {
  // Con el shot en marcha, 2 clics CORTAN (no cancelan): un doble clic al querer cortar no tira el shot
  if (shotPhase == ShotPhase::Running) {
    espressoClick();
    Serial.println("[BOTON] 2-Clicks con el shot en marcha: corte.");
    return;
  }
  if (shotPhase == ShotPhase::Settling) return;   // midiendo el goteo: se guarda solo en 3 s
  if (espgActive()) {
    pourSavedBannerUntilMs = 0;
    espgDoubleClick();
    return;
  }
  if (brewMode == BrewMode::PourOver && shotPhase == ShotPhase::Idle) {
    pourSavedBannerUntilMs = 0;
    if (guideRecipeEditing()) guideRecipeDone();   // 2 clics editando la receta: guardar y salir
    else                      guideTare();
    return;
  }
  // Doble clic: Tara + Reset inmediato en 0 ms (NO guardar en Flash NVS ni mostrar banner de 2.2s;
  // el guardado a Flash NVS se realiza únicamente al detener la extracción con 1 Clic).
  pourSavedBannerUntilMs = 0;
  timerRunning           = false;
  timerAccumulatedMs     = 0;
  autoTimerArmed         = autoTimerEnabled;
  resetLivePourRecording();
  pendingScaleTare       = false;
  espressoCancelShot();  // espresso: cancela el shot y arma el arranque con la primera gota
  executeTimemoreTare(); // Ejecutar TARA por Software (0 ms) sin activar el Zero-Lock interno de la Dot
  Serial.println("[BOTON] 2-Clicks: TARA Instantanea (0.0g) + Cronometro REINICIADO a 0.0s.");
}

// Historial que muestra el visor: shots o pour-overs
static uint8_t viewerCount() { return viewerShowsShots ? savedShotsCount : savedPoursCount; }
static int8_t& viewerSlot()   { return viewerShowsShots ? selectedShotSlot : selectedPourSlot; }

// Pantalla TDS (R2): registro destino = el último del modo actual; girar recorre el historial
static void tdsSelectRecord(int8_t step) {
  const bool shot = (brewMode == BrewMode::Espresso);
  const uint8_t n = shot ? savedShotsCount : savedPoursCount;
  r2TargetIsShot = shot;
  if (n == 0) { r2TargetId = 0; return; }
  int idx = n - 1;
  for (uint8_t i = 0; i < n; i++) {
    const uint16_t id = shot ? savedShots[i].shotId : psramSavedPours[i].pourId;
    if (id == r2TargetId) idx = i;
  }
  if (step == 0 && r2TargetId == 0) idx = n - 1;
  idx = ((idx + step) % n + n) % n;
  r2TargetId = shot ? savedShots[idx].shotId : psramSavedPours[idx].pourId;
}

// "¿Cómo sabe?" (antes de ver el gráfico) y gráfico de control con la sugerencia
static bool chartFromViewer = false;

void beginTasteInput() {
  tasteStep = 0;
  tasteAB   = 0;
  tasteST   = 0;
  int8_t ab, st;
  if (recordTaste(r2TargetIsShot, r2TargetId, &ab, &st)) { tasteAB = ab; tasteST = st; }
  uiState = UiState::Taste;
  uiNeedsImmediateRedraw = true;
}

static void openChart(bool shot, uint16_t id, bool fromViewer) {
  r2TargetIsShot  = shot;
  r2TargetId      = id;
  chartFromViewer = fromViewer;
  chartShowAdvice = false;
  uiState         = UiState::Chart;
}

// fromGuide: se llega girando desde el resumen de una guía. Ahí el giro es "seguir": salta el cero y,
// en la muestra, sale (no recorre el historial, que era lo que hacía y dejaba al usuario perdido).
static unsigned long tdsStepMs = 0;
static void openTdsScreen(bool fromGuide = false) {
  tdsFromGuide = fromGuide;
  tdsStepMs    = millis();
  r2ZeroStep = true;   // primero el cero con el agua del café (girar lo salta)
  r2TargetId = 0;
  tdsSelectRecord(0);
  uiState = UiState::TdsMeasure;
  r2Request();
}

// Al salir de la edición de un valor del menú, guardarlo en la NVS
static void commitMenuEdit() {
  if (uiState != UiState::MenuEdit) return;
  if (menuEditItem == MI_GRIND || menuEditItem == MI_BAG) {   // la bolsa va con la molienda
    saveGrindSettings();
    if (menuEditItem == MI_BAG) Serial.printf("[EXTRACCION] Bolsa en uso: #%u\n", currentBagId);
    return;
  }
  saveEspressoSettings();
}

void executeButtonMultiClickAction(uint8_t clicks) {
  if (clicks == 0) return;
  uiNeedsImmediateRedraw = true;
  registerUserOrScaleActivity();

  const bool inMenu = (uiState == UiState::Menu || uiState == UiState::MenuEdit);

  // 3 CLICKS: Abrir / Cerrar Menú (o salir del visor del historial)
  if (clicks >= 3) {
    guideRecipeDone();   // si se estaba editando la receta del pour-over, se guarda
    espgRecipeDone();    // ... o la del espresso
    if (uiState == UiState::PourViewer || uiState == UiState::TdsMeasure) {
      r2CancelMeasure();
      uiState = UiState::Main;
    } else if (inMenu) {
      commitMenuEdit();
      uiState = UiState::Main;
    } else {
      uiState = UiState::Menu;
    }
    triggerLedFlash();
    Serial.printf("[BOTON] 3-Clicks: Menu %s.\n", (uiState == UiState::Menu) ? "ABIERTO" : "CERRADO");
    return;
  }

  // 2 CLICKS: En pantalla principal -> TARA + Reset Cronómetro; en Menú/Visor -> Salir a pantalla principal
  if (clicks == 2) {
    if (uiState != UiState::Main) {
      r2CancelMeasure();
      commitMenuEdit();
      uiState = UiState::Main;
      triggerLedFlash();
    } else {
      tareAndResetStopwatch();
    }
    return;
  }

  // 1 CLICK: En pantalla principal -> Cronómetro / shot; en Menú -> Confirmar opción; en Visor -> Cambiar página
  if (clicks == 1) {
    if (uiState == UiState::Profile) {
      uiState = UiState::Main;
      return;
    }
    if (uiState == UiState::Taste) {
      if (tasteStep == 0) {
        tasteStep = 1;
      } else {
        storeTaste(r2TargetIsShot, r2TargetId, tasteAB, tasteST);
        openChart(r2TargetIsShot, r2TargetId, false);
      }
      return;
    }
    if (uiState == UiState::Chart) {
      int8_t ab, st;
      if (chartShowAdvice && !recordTaste(r2TargetIsShot, r2TargetId, &ab, &st)) beginTasteInput();
      else if (chartShowAdvice && chartFromViewer) {
        uiState = UiState::PourViewer;
        pourViewerShowSendPage = !r2TargetIsShot;   // pour-over: a "Enviar a Beanconqueror"
      }
      else if (chartShowAdvice) uiState = UiState::Main;
      else chartShowAdvice = true;
      return;
    }
    if (uiState == UiState::TdsMeasure) {
      if (r2State == R2State::Calibrating)                  return;
      if (r2ZeroStep) {                                     // paso 1: hacer el cero
        r2RequestZero();
        return;
      }
      if (r2State == R2State::Measuring)                    r2CancelMeasure();
      else if (r2State == R2State::Ready && r2TargetId != 0) r2StartMeasure();
      else                                                  r2Request();
      return;
    }
    if (uiState == UiState::PourViewer) {
      if (viewerCount() == 0) {
        uiState = UiState::Main;
      } else {
        // 1 Click dentro del visor: GRÁFICA -> FICHA -> (con TDS) GRÁFICO DE CONTROL -> (pour-over) ENVIAR
        // A BEANCONQUEROR -> GRÁFICA. En la página de enviar, el clic envía (WiFi y QR, 77_compartir.ino).
        const bool shot = viewerShowsShots;
        const uint16_t id = shot ? savedShots[selectedShotSlot].shotId : psramSavedPours[selectedPourSlot].pourId;
        if (pourViewerShowSendPage) {
          pourViewerShowSendPage = false;
          enterShareMode(id, false);
        } else if (pourViewerShowStatsPage && recordTds(shot, id, nullptr, nullptr)) {
          pourViewerShowStatsPage = false;
          openChart(shot, id, true);
        } else if (pourViewerShowStatsPage && !shot) {
          pourViewerShowStatsPage = false;
          pourViewerShowSendPage  = true;
        } else {
          pourViewerShowStatsPage = !pourViewerShowStatsPage;
        }
      }
    } else if (inMenu) {
      uint8_t ids[MENU_MAX_ITEMS];
      const uint8_t n = buildMenuItems(ids);
      if (menuSelectedIndex >= n) menuSelectedIndex = 0;
      const uint8_t item = ids[menuSelectedIndex];
      const bool confirmed = menuConfirmArmed(item);
      menuConfirmItem = 0xFF;   // cualquier clic cierra la confirmación pendiente
      switch (item) {
        case MI_CLEAR_HIST:    // 1er clic: "SEGURO?"; 2º clic: borra el historial del modo actual
        case MI_RESET_TASTE:   // ... o reinicia lo aprendido del gusto
        case MI_NEW_BEANS:     // ... o la bolsa con ese número pasa a ser otro café
        case MI_CLEAR_RET:     // ... o la retención media del molino vuelve a empezar
          if (!confirmed) {
            menuConfirmItem    = item;
            menuConfirmUntilMs = millis() + MENU_CONFIRM_MS;
            break;
          }
          if (item == MI_RESET_TASTE)                 resetTasteLearning();
          else if (item == MI_NEW_BEANS)              newBeansInCurrentBag();
          else if (item == MI_CLEAR_RET)              clearGrinderRetention();
          else if (brewMode == BrewMode::Espresso)    clearShotHistory();
          else                                        clearPourHistory();
          triggerLedFlash();
          break;
        case MI_MODE:
        {
          setBrewMode(nextBrewMode());
          // Las opciones cambian con el modo: el cursor sigue sobre "Modo"
          uint8_t nids[MENU_MAX_ITEMS];
          const uint8_t nn = buildMenuItems(nids);
          for (uint8_t k = 0; k < nn; k++) if (nids[k] == MI_MODE) menuSelectedIndex = static_cast<int8_t>(k);
          break;
        }
        case MI_HISTORY:   // historial del modo actual
          uiState                 = UiState::PourViewer;
          viewerShowsShots        = (brewMode == BrewMode::Espresso);
          pourViewerShowStatsPage = false;
          pourViewerShowSendPage  = false;
          if (viewerCount() > 0) viewerSlot() = static_cast<int8_t>(viewerCount() - 1);
          break;
        case MI_DOSE:          // valores editables: 1 clic entra, girar ajusta, 1 clic guarda
        case MI_RATIO:
        case MI_TARGET_TIME:
        case MI_GRIND:
        case MI_BAG:           // bolsa en uso (1..99): cada bolsa recuerda su mejor molienda
          if (uiState == UiState::MenuEdit) {
            commitMenuEdit();
            uiState = UiState::Menu;
          } else {
            menuEditItem = item;
            uiState = UiState::MenuEdit;
          }
          break;
        case MI_TDS:           // medida de TDS con el DiFluid R2
          openTdsScreen();
          break;
        case MI_PROFILE:       // lo que ha aprendido la red neuronal
          profileShown = static_cast<uint8_t>(brewMode);
          uiState = UiState::Profile;
          break;
        case MI_GRIND_DIR:     // sentido del molino
          grindUpCoarser = !grindUpCoarser;
          saveGrindSettings();
          break;
        case MI_LANG:          // idioma de la pantalla
          uiEnglish = !uiEnglish;
          saveLanguageToNVS();
          break;
        case MI_BRIGHT:
          oledBrightnessLevel = (oledBrightnessLevel + 1) % 3;
          oledSetContrast(getActiveOledContrast());
          break;
        case MI_BRIDGE:        // reinicia la pila BLE: la Dot se reconecta en ~2 s
          setBookooBridgeEnabled(!bookooBridgeEnabled);
          break;
        case MI_SCALE:         // báscula del workflow: AUTO -> DOT -> MINI (la Mini apaga el puente)
          setScalePref(static_cast<uint8_t>((scalePref + 1) % 3));
          break;
        case MI_RELINK:        // olvidar la Dot (borra la NVS de la báscula)
          uiState = UiState::Main;
          clearScaleFromNVS();
          break;
        case MI_UPDATE:        // actualización por Bluetooth (página Web Bluetooth de docs/ota, PIN en pantalla)
          uiState = UiState::Main;
          enterBleOtaMode();
          break;
        case MI_SLEEP:
          uiState = UiState::Main;
          enterDeepSleepMode(TR("APAGADO MANUAL", "POWER OFF"));
          break;
        case MI_EXIT:
        default:
          commitMenuEdit();
          uiState = UiState::Main;
          break;
      }
    } else if (espgActive()) {
      espgClick();             // espresso guiado: receta, tara del paso o shot
    } else if (brewMode == BrewMode::Espresso) {
      espressoClick();         // shot: arranca / corta
    } else {
      // Pour-over: en Listo el clic edita la receta; en los pasos de pesar, tara. En los vertidos no hace
      // nada (tarar ahí reinicia los vertidos: eso es con 2 clics). Las vistas, con la pulsación larga.
      if (guideStep == GuideStep::Ready && currentScreenView == 0) guideRecipeClick();
      else if (guideIsWeighStep(guideStep))                         guideTare();
    }
  }
}

// En pantalla principal (espresso): las 4 vistas (todas con el PESO como protagonista) y, con la máquina
// conectada por el puente, una 5ª vista de diagnóstico del puente
void cycleMainView(int dir) {
  const int nViews = NUM_SCREEN_VIEWS + (bookooMachineConnected ? 1 : 0);
  int cur = (currentScreenView < nViews) ? static_cast<int>(currentScreenView) : 0;
  int nextView = (cur + dir) % nViews;
  if (nextView < 0) nextView += nViews;
  currentScreenView = static_cast<uint8_t>(nextView);
  Serial.printf("[ENCODER] Vista de pantalla cambiada a: %u\n", currentScreenView);
}

// Pulsación larga: siguiente vista (solo en la pantalla principal)
void longPressAction() {
  if (uiState != UiState::Main) return;
  uiNeedsImmediateRedraw = true;
  registerUserOrScaleActivity();
  triggerLedFlash();
  if (brewMode == BrewMode::PourOver && shotPhase == ShotPhase::Idle) {
    if (guideRecipeEditing()) guideRecipeDone();
    guideNextView();
  } else {
    espgRecipeDone();
    cycleMainView(1);
  }
  Serial.printf("[BOTON] Pulsacion larga: vista %u.\n", currentScreenView);
}

void applyEncoderDelta(int32_t delta) {
  {
    uiNeedsImmediateRedraw = true;
    registerUserOrScaleActivity();

    if (uiState == UiState::Profile) {
      profileShown = static_cast<uint8_t>((profileShown + (delta > 0 ? 1 : 2)) % 3);
    } else if (uiState == UiState::Taste) {
      int8_t& v = (tasteStep == 0) ? tasteAB : tasteST;
      v = static_cast<int8_t>(constrain(static_cast<int>(v) + (delta > 0 ? 1 : -1), -2, 2));
    } else if (uiState == UiState::Chart) {
      chartShowAdvice = !chartShowAdvice;
    } else if (uiState == UiState::TdsMeasure) {
      // Medio segundo entre pasos: las muescas sobrantes del giro que trajo aquí no saltan nada
      if ((uint32_t)(millis() - tdsStepMs) < 500UL) return;
      tdsStepMs = millis();
      if (r2ZeroStep) {
        if (r2State != R2State::Calibrating) r2ZeroStep = false;   // ya hay cero de hoy: a la muestra
      } else if (r2State != R2State::Measuring) {
        if (tdsFromGuide) {                                         // sin medir: fuera, a la guía
          r2CancelMeasure();
          uiState = UiState::Main;
          Serial.println("[TDS] Salida sin medir (giro).");
        } else {
          tdsSelectRecord(delta > 0 ? 1 : -1);                      // desde el menú: elegir el café
        }
      }
    } else if (uiState == UiState::PourViewer) {
      const uint8_t n = viewerCount();
      if (n > 0) {
        int8_t& slot = viewerSlot();
        slot = static_cast<int8_t>(slot + (delta > 0 ? 1 : -1));
        while (slot < 0) slot += n;
        while (slot >= n) slot -= n;
      }
    } else if (uiState == UiState::MenuEdit) {
      const float d = static_cast<float>(delta);
      if (menuEditItem == MI_DOSE) {
        espDoseGrams = constrain(roundf((espDoseGrams + d * 0.1f) * 10.0f) / 10.0f, ESP_DOSE_MIN_G, ESP_DOSE_MAX_G);
      } else if (menuEditItem == MI_RATIO) {
        espRatio = constrain(roundf((espRatio + d * 0.1f) * 10.0f) / 10.0f, ESP_RATIO_MIN, ESP_RATIO_MAX);
      } else if (menuEditItem == MI_GRIND) {
        nudgeGrind(delta);
      } else if (menuEditItem == MI_TARGET_TIME) {
        espTargetSec = static_cast<uint8_t>(constrain(static_cast<int>(espTargetSec) + static_cast<int>(delta),
                                                      static_cast<int>(ESP_TIME_MIN_S), static_cast<int>(ESP_TIME_MAX_S)));
      } else if (menuEditItem == MI_BAG) {
        currentBagId = static_cast<uint16_t>(constrain(static_cast<int>(currentBagId) + static_cast<int>(delta), 1, 99));
      }
    } else if (uiState == UiState::Menu) {
      menuConfirmItem = 0xFF;   // mover el cursor cancela un "SEGURO?" pendiente
      uint8_t ids[MENU_MAX_ITEMS];
      const int8_t n = static_cast<int8_t>(buildMenuItems(ids));
      menuSelectedIndex = static_cast<int8_t>(menuSelectedIndex + delta);
      while (menuSelectedIndex < 0) menuSelectedIndex += n;
      while (menuSelectedIndex >= n) menuSelectedIndex -= n;
    } else if (brewMode == BrewMode::PourOver && shotPhase == ShotPhase::Idle) {
      // Pour-over guiado: el giro avanza o deshace el paso (una muesca = un paso)
      pourSavedBannerUntilMs = 0;
      if (guideRecipeEditing())                 guideRecipeAdjust(delta);   // receta: ajusta el valor
      else if (guideRotate(delta > 0 ? 1 : -1)) openTdsScreen(true);            // del resumen a la medida de TDS
    } else if (espgActive()) {
      // Espresso guiado: igual que el pour-over (con el shot en marcha, girar no hace nada)
      pourSavedBannerUntilMs = 0;
      if (espgRecipeEditing())                 espgRecipeAdjust(delta);
      else if (espgRotate(delta > 0 ? 1 : -1)) openTdsScreen(true);
    } else {
      cycleMainView(delta > 0 ? 1 : -1);
    }
  }

}

void handleRotaryEncoder() {
  // 1. Procesar giro en cuadratura desde el periférico PCNT por hardware del ESP32-S3.
  //    Acumulador con histéresis: una muesca cuenta al acumular 3 de sus 4 pulsos, y el resto (-1) queda
  //    pendiente. Así el umbral cae a media transición, NO en la posición de reposo: un rebote de un
  //    pulso (4->3->4) ya no hace oscilar la muesca (antes: count/4 truncado, umbral justo en reposo).
  int32_t encCount = getEncoderPulseCount();
  int32_t encStep  = encCount - lastEncPulseCount;
  lastEncPulseCount = encCount;
  if (encStep > 4000 || encStep < -4000) encStep = 0;  // salto anómalo (desbordamiento): ignorar
  encPulseAccum += encStep;
  int32_t delta = 0;
  while (encPulseAccum >= ENC_STEPS_PER_DETENT - 1) {
    encPulseAccum -= ENC_STEPS_PER_DETENT;
    delta++;
  }
  while (encPulseAccum <= -(ENC_STEPS_PER_DETENT - 1)) {
    encPulseAccum += ENC_STEPS_PER_DETENT;
    delta--;
  }

  if (delta != 0) applyEncoderDelta(delta);

  // 2. Procesar botón Push del Encoder (PIN_ENC_SW = GPIO 12, activo en LOW)
  //    - 1 Click:  Cronómetro Start / Stop (o confirmar en menú)
  //    - 2 Clicks: TARA (0.0 g) + Reset Cronómetro (0.0 s)
  //    - 3 Clicks: Abrir / Cerrar Menú
  bool swDown = (digitalRead(PIN_ENC_SW) == LOW);
  unsigned long now = millis();

  if (swDown && !encSwPressed) {
    encSwPressed     = true;
    encSwLongHandled = false;
    encSwDownMs      = now;
    registerUserOrScaleActivity();
  } else if (swDown && encSwPressed) {
    // Pulsación larga (>= 0,6 s): cambiar de vista (se ejecuta al cumplirse, sin esperar a soltar)
    if (!encSwLongHandled && encClickCount == 0 && (now - encSwDownMs >= LONG_PRESS_MS)) {
      encSwLongHandled = true;
      longPressAction();
    }
  } else if (!swDown && encSwPressed) {
    unsigned long heldMs = now - encSwDownMs;
    encSwPressed = false;

    if (!encSwLongHandled && heldMs >= 25UL) {
      encClickCount++;
      encLastReleaseMs = now;
      // Si ya llegó al 3er clic (Triple Click), ejecutar de inmediato sin esperar timeout
      if (encClickCount >= 3) {
        uint8_t c = encClickCount;
        encClickCount = 0;
        executeButtonMultiClickAction(c);
      }
    }
  }

  // Si hay 1 o 2 clics acumulados y ya expiró la ventana multi-clic, ejecutar acción
  if (!encSwPressed && encClickCount > 0 && (now - encLastReleaseMs >= MULTI_CLICK_GAP_MS)) {
    uint8_t c = encClickCount;
    encClickCount = 0;
    executeButtonMultiClickAction(c);
  }
}

void handleBootButton() {
  bool isDown = (digitalRead(PIN_BOOT_BUTTON) == LOW);
  unsigned long now = millis();

  if (isDown && !bootBtnPressed) {
    bootBtnPressed     = true;
    bootBtnLongHandled = false;
    bootBtnDownMs      = now;
    registerUserOrScaleActivity();
  } else if (isDown && bootBtnPressed) {
    if (!bootBtnLongHandled && bootClickCount == 0 && (now - bootBtnDownMs >= BTN_NVS_RESET_MS)) {
      bootBtnLongHandled = true;
      clearScaleFromNVS();
    }
  } else if (!isDown && bootBtnPressed) {
    unsigned long heldMs = now - bootBtnDownMs;
    bootBtnPressed = false;

    if (!bootBtnLongHandled && heldMs >= 25UL) {
      bootClickCount++;
      bootLastReleaseMs = now;
      if (bootClickCount >= 3) {
        uint8_t c = bootClickCount;
        bootClickCount = 0;
        executeButtonMultiClickAction(c);
      }
    }
  }

  if (!bootBtnPressed && bootClickCount > 0 && (now - bootLastReleaseMs >= MULTI_CLICK_GAP_MS)) {
    uint8_t c = bootClickCount;
    bootClickCount = 0;
    executeButtonMultiClickAction(c);
  }
}

// Salida del autotest: espera (hasta 300 ms) a que haya hueco en el FIFO USB para no perder líneas,
// porque el Serial no bloqueante descarta lo que no cabe.
static void selfTestPrint(const char* line) {
  unsigned long t0 = millis();
  while (!SafeUsbSerial.canWrite() && (millis() - t0) < 300UL) {
    delay(2);
  }
  Serial.println(line);
}

// Captura de pantalla (orden 's'): vuelca el framebuffer de la OLED (128x64, 8 páginas de 128 bytes;
// bit 0 de cada byte = fila superior de la página) en hexadecimal. tools/oled_capture.js lo convierte
// en PNG.
// El Serial no bloqueante solo garantiza 64 bytes libres: cada línea (263 caracteres) se envía en trozos
// de 32 bytes del framebuffer (64 caracteres), esperando hueco antes de cada uno.
static void waitSerialRoom() {
  unsigned long t0 = millis();
  while (!SafeUsbSerial.canWrite() && (millis() - t0) < 300UL) delay(2);
}

static void dumpOledFramebuffer() {
  char part[8 + 64 + 1];
  selfTestPrint("[FB] BEGIN 128x64");
  for (uint8_t page = 0; page < 8; page++) {
    const uint8_t* src = &oledBuffer[page * 128];
    snprintf(part, sizeof(part), "[FB] %u ", page);
    waitSerialRoom();
    Serial.print(part);
    for (uint8_t x = 0; x < 128; x += 32) {
      int n = 0;
      for (uint8_t i = 0; i < 32; i++) n += snprintf(part + n, sizeof(part) - n, "%02X", src[x + i]);
      waitSerialRoom();
      Serial.print(part);
    }
    waitSerialRoom();
    Serial.println();
  }
  selfTestPrint("[FB] END");
}

// Número con signo y decimales que sigue a una orden ('=-1', '=315.4')
static float readSerialFloat() {
  char b[16];
  uint8_t n = 0;
  unsigned long t0 = millis();
  while ((millis() - t0) < 300UL && n < sizeof(b) - 1) {
    if (Serial.available() <= 0) { delay(1); continue; }
    const int ch = Serial.peek();
    if (!((ch >= '0' && ch <= '9') || ch == '.' || (ch == '-' && n == 0))) break;
    b[n++] = static_cast<char>(Serial.read());
    t0 = millis();
  }
  b[n] = '\0';
  return n ? strtof(b, nullptr) : 0.0f;
}

// Número decimal que sigue a una orden (espera hasta 300 ms entre dígitos)
static uint32_t readSerialNumber() {
  uint32_t v = 0;
  unsigned long t0 = millis();
  while ((millis() - t0) < 300UL) {
    if (Serial.available() <= 0) { delay(1); continue; }
    const int ch = Serial.peek();
    if (ch < 0x30 || ch > 0x39) break;
    Serial.read();
    v = v * 10UL + static_cast<uint32_t>(ch - 0x30);
    t0 = millis();
  }
  return v;
}

void setClockFromEpoch(uint32_t epoch, int16_t tzMin);   // 75_wifi_time.ino

void handleSerialCommands() {
  while (Serial.available() > 0) {
    char c = static_cast<char>(Serial.read());
    if (c == '\r' || c == '\n') continue;
    if (c == 'x' || c == 'X') {
      // Autotest de los módulos puros: protocolo Timemore y motor de caudal (src/selftest.cpp)
      runSelfTests(selfTestPrint);
    } else if (c == 's' || c == 'S') {
      dumpOledFramebuffer();
    } else if (c == 'd' || c == 'D') {
      // Pour-over de demostración (solo RAM) y su banner de guardado
      injectDemoPourOver();
    } else if (c == 'k' || c == 'K') {
      // Cambiar de modo (pour-over <-> espresso), como Menú -> 1. Modo
      setBrewMode(nextBrewMode());
      uiNeedsImmediateRedraw = true;
    } else if (c == 'e' || c == 'E') {
      // Demostración en vivo de un espresso con la receta actual
      startDemoEspresso();
    } else if (c == 'v' || c == 'V') {
      // Demostración en vivo de un V60 (2:45 en tiempo real), para grabar la pantalla
      startDemoLivePour();
    } else if (c >= '0' && c <= '3') {
      uiState = UiState::Main;
      currentScreenView = static_cast<uint8_t>(c - '0');
      pourSavedBannerUntilMs = 0;
      uiNeedsImmediateRedraw = true;
    } else if (c == 'g' || c == 'G' || c == 'i' || c == 'I') {
      // Visor del historial en el último pour-over: 'g' gráfica, 'i' ficha
      uiState = UiState::PourViewer;
      viewerShowsShots = (brewMode == BrewMode::Espresso);
      pourViewerShowStatsPage = (c == 'i' || c == 'I');
      pourViewerShowSendPage  = false;
      if (viewerCount() > 0) viewerSlot() = static_cast<int8_t>(viewerCount() - 1);
      pourSavedBannerUntilMs = 0;
      uiNeedsImmediateRedraw = true;
    } else if (c == 'n' || c == 'N') {
      // Historial de pour-overs en la página "Enviar a Beanconqueror" del último (capturas y vídeo)
      uiState = UiState::PourViewer;
      viewerShowsShots = false;
      pourViewerShowStatsPage = false;
      pourViewerShowSendPage  = true;
      if (savedPoursCount > 0) selectedPourSlot = static_cast<int8_t>(savedPoursCount - 1);
      pourSavedBannerUntilMs = 0;
      uiNeedsImmediateRedraw = true;
    } else if (c == 'h' || c == 'H') {
      uiEnglish = !uiEnglish;   // idioma de la pantalla, como Menú -> Idioma
      saveLanguageToNVS();
      uiNeedsImmediateRedraw = true;
      Serial.printf("[UI] Idioma: %s\n", uiEnglish ? "ingles" : "espanol");
    } else if (c == 'm' || c == 'M') {
      uiState = UiState::Menu;
      menuSelectedIndex = 0;
      pourSavedBannerUntilMs = 0;
      uiNeedsImmediateRedraw = true;
    } else if (c == 'o' || c == 'O') {
      // Cero del R2 (agua del café en el prisma), como 1 clic en el paso del cero
      openTdsScreen();
      r2RequestZero();
      uiNeedsImmediateRedraw = true;
    } else if (c == 'u' || c == 'U') {
      // Medir TDS (como 1 clic en la pantalla TDS): abre la pantalla si hace falta
      if (uiState != UiState::TdsMeasure) openTdsScreen();
      r2ZeroStep = false;
      if (r2State == R2State::Ready) r2StartMeasure(); else r2Request();
      uiNeedsImmediateRedraw = true;
    } else if (c == '<' || c == '>') {
      applyEncoderDelta(c == '>' ? 1 : -1);   // giro simulado
    } else if (c == 'p' || c == 'P') {
      // Tu gusto (red neuronal)
      profileShown = static_cast<uint8_t>(brewMode);
      uiState = UiState::Profile;
      pourSavedBannerUntilMs = 0;
      uiNeedsImmediateRedraw = true;
    } else if (c == 'z' || c == 'Z') {
      // Poner el reloj: z<segundos desde 1970, UTC> (zona: la guardada)
      setClockFromEpoch(readSerialNumber(), tzOffsetMin);
      uiNeedsImmediateRedraw = true;
    } else if (c == '#') {
      resetTasteModel();
    } else if (c == '.') {
      executeButtonMultiClickAction(1);        // clic simulado
    } else if (c == ':') {
      executeButtonMultiClickAction(2);        // doble clic simulado
    } else if (c == ';') {
      longPressAction();                       // pulsación larga simulada
    } else if (c == '?') {
      espgPrintKnownVessels();                 // vasos que recuerda la guía (48_guia_espresso)
    } else if (c == '^') {
      // ^<g>: fija el goteo aprendido del espresso (0..8 g) y lo guarda
      const float g = readSerialFloat();
      if (g >= 0.0f && g < 8.0f) {
        espRebaseAvgGrams = g;
        saveEspressoSettings();
        Serial.printf("[SHOT] Goteo aprendido fijado en %.2f g.\n", g);
      }
    } else if (c == '=') {
      simManualSet(readSerialFloat());         // báscula simulada: =<g> peso bruto, =-1 salir (30_storage)
    } else if (c == '+') {
      simManualPour(readSerialFloat());        // báscula simulada: +<g> vierte (a 4 g/s, o lo que diga *)
    } else if (c == '*') {
      simManualRate(readSerialFloat());        // báscula simulada: *<g/s> caudal del vertido (espresso ~2)
    } else if (c == 'j' || c == 'J') {
      // TDS simulado (1.61 %) para el registro de la pantalla TDS, y a "¿cómo sabe?"
      if (uiState != UiState::TdsMeasure) openTdsScreen();
      if (r2TargetId != 0) {
        storeTdsResult(r2TargetIsShot, r2TargetId, tds::pack(r2TargetIsShot ? 9.6f : 1.61f, tds::FLAG_VALID));
        beginTasteInput();
      }
      pourSavedBannerUntilMs = 0;
    } else if (c == 'y' || c == 'Y') {
      // Pantalla TDS (R2) del último registro del modo actual
      openTdsScreen();
      pourSavedBannerUntilMs = 0;
      uiNeedsImmediateRedraw = true;
    } else if (c == 'w' || c == 'W') {   // 'W': con la red propia del display
      if (savedPoursCount > 0) enterShareMode(psramSavedPours[savedPoursCount - 1].pourId, c == 'W');
      else Serial.println("[COMPARTIR] No hay pour-overs guardados.");
    } else if (c == 'l' || c == 'L') {
      traceListSerial();                        // trazas guardadas (47_trazas.ino)
    } else if (c == 'f' || c == 'F') {
      traceDumpSerial(readSerialNumber());      // f<n>: traza n en CSV; 'f' sola: la última
    } else if (c == 'q' || c == 'Q') {
      // Sonda de la cola de la Dot: el tiempo hasta la respuesta es el tamaño de su cola (DOT_COLA_BLE.md)
      sendQueueProbe();
    } else if (c == 't' || c == 'T') {
      pendingScaleTare = true;
    } else if (c == 'b' || c == 'B') {
      setBookooBridgeEnabled(!bookooBridgeEnabled);
    } else if (c == '%') {
      setScalePref(static_cast<uint8_t>((scalePref + 1) % 3));   // báscula: AUTO -> DOT -> MINI
    } else if (c == 'r' || c == 'R') {
      clearScaleFromNVS();
    } else if (c == 'c' || c == 'C') {
      timerRunning       = false;
      timerAccumulatedMs = 0;
      autoTimerArmed     = true;
      Serial.println("[SERIAL] Cronometro reiniciado a 0.0s.");
    }
  }
}
