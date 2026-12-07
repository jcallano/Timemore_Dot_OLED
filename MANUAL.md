# Manual de uso

Display para la báscula **Timemore Black Mirror Dot** (o una **BooKoo Mini**): le da a la báscula la pantalla y los botones que no trae, guía cada preparación paso a paso y permite usar la Dot como báscula de una cafetera **Wendougee** (Lita, Lita BA o Data-S, con E-Bar o GeeFlow). Probado con una **Lita BA**.

Tiene tres modos: **pour-over**, **espresso** y **AeroPress**. Se cambia en *Menú → Modo* y se recuerda al apagar.

---

## 1. Primeros pasos

1. Enciende la báscula: la Dot o la BooKoo Mini.
2. Enciende el display con el interruptor. Arriba en la pantalla aparece `BUSCANDO BASCULA` y el LED parpadea en amarillo.
3. La primera vez, el display se vincula a la primera báscula que encuentre y la recuerda. A partir de ahí solo se conecta a esa (recuerda una Dot y una Mini).
4. Cuando conecta, el LED pasa a verde y aparece el peso.

Si la báscula se apaga o se aleja, el display la vuelve a buscar solo.

**Una sola báscula a la vez.** *Menú → Báscula* elige cuál usar:

| Opción | Qué hace |
| :--- | :--- |
| **AUTO** | La primera que aparezca (con el puente BooKoo encendido, solo la Dot) |
| **DOT** | Solo la Timemore Dot |
| **MINI** | Solo la BooKoo Mini. Apaga el puente: la Mini ya se conecta sola a la Wendougee |

La **BooKoo Mini** se usa igual que la Dot. Ponla en el **modo de solo peso** (con sus botones): en los modos con cronómetro o automático se tara sola, y entonces la barra superior muestra `[MODO]`. La pantalla de la Mini y la del display no marcan lo mismo: el display tara por software y la Mini sigue mostrando el peso bruto. Mientras está conectada, el display le pide cada 25 s que no se apague (desde el firmware V1.4.3 de la Mini).

**Vincular otra báscula:** *Menú → Re-vincular basc.*, o mantén pulsado el botón **BOOT** de la placa 4 s. El display olvida las básculas recordadas y busca la siguiente que esté encendida.

---

## 2. Controles

Todo se maneja con el **encoder**: se gira y se pulsa. El botón BOOT de la placa admite los mismos clics.

Las tres guías (pour-over, espresso y AeroPress) se manejan igual:

| Acción | En una guía | En el menú | En el historial |
| :--- | :--- | :--- | :--- |
| **Girar** | **Siguiente / anterior paso.** En los pasos de pesar, girar **guarda** lo que marca la báscula | Mover el cursor / ajustar el valor | Elegir preparación |
| **1 clic** | En la receta (primer paso): editarla. En los pasos de pesar: **tara**. En el shot: empezar / cortar | Entrar / confirmar | Página siguiente (gráfica, ficha, enviar a Beanconqueror) |
| **2 clics** | Tara del paso (sin perder lo ya pesado). En los vertidos, empezar de nuevo. En el resumen, volver a la receta | Salir | Salir |
| **Mantener 0,6 s** | **Cambiar de vista** (3.1) | | |
| **3 clics** | Abrir el menú | Cerrar el menú | Salir |
| **BOOT mantenido 4 s** | Olvidar las básculas recordadas | | |

Los clics seguidos deben llegar con menos de 0,3 s entre uno y otro.

> La tara la hace el display, no la báscula. Así la Dot no activa su bloqueo de cero (*zero-lock*), que retrasa las lecturas. Si pulsas el botón de tara de la propia báscula, el display lo detecta y anula su tara.

---

## 3. Modos

### 3.1 Pesaje (pantalla normal)

Es la pantalla al encender. El peso se ve siempre en grande y lo acompaña una de estas vistas. Se cambia de vista **manteniendo pulsado el encoder 0,6 s** (el giro avanza los pasos de la guía).

| Vista | Pour-over | Espresso y AeroPress |
| :--- | :--- | :--- |
| **0** | **Paso guiado**: qué hacer ahora, el peso, el caudal con su medidor y la barra hacia el agua objetivo (3.2) | **Paso guiado** (3.3 y 3.4). En el paso del shot, la vista del shot |
| **1 · Báscula** | Solo el peso, gigante, y el paso en curso | Solo el peso, gigante, y el cronómetro |
| **2** | **Perfil en vivo**: la gráfica del pour-over dibujándose mientras preparas (3.2) | Barra de caudal (0-5 g/s), caudal en g/s y cronómetro |
| **3** | | Curva en vivo del caudal de los últimos 16 s |

**Barra superior de las guías:** a la izquierda, el paso; a la derecha, el número de paso (`3/10`) o el cronómetro y un recuadro negro que alterna cada 3 s entre la **báscula con su batería** (`MINI 90%`, `DOT 85%`) y la **batería del display** (icono y porcentaje). Si no cabe todo, se quita el número de paso; el cronómetro no se quita nunca. Sin báscula, dice `SIN DOT`, `SIN MINI` o `SIN BASC.`, según la elegida en el menú.

| Báscula y su batería | 3 s después: batería del display |
| :---: | :---: |
| <img src="docs/img/pantallas/guia/01_listo.png" width="340" alt="Barra superior: POUR-OVER y el recuadro DOT 100%"> | <img src="docs/img/pantallas/guia/00_barra_display.png" width="340" alt="Barra superior: POUR-OVER y el recuadro con el icono de batería del display y 100%"> |

| Vista 1 · Báscula | Espresso, vista 2 · Caudal | Espresso, vista 3 · Gráfica |
| :---: | :---: | :---: |
| <img src="docs/img/pantallas/06_vista1_bascula.png" width="260" alt="Vista báscula: peso gigante"> | <img src="docs/img/pantallas/07_vista2_caudal.png" width="260" alt="Vista caudal: barra y caudal en g/s"> | <img src="docs/img/pantallas/08_vista3_grafica.png" width="260" alt="Vista gráfica: curva del caudal en vivo"> |

En la vista 1 (y en las 2 y 3 de espresso y AeroPress), la barra superior indica la báscula (`DOT:OK` o `MINI`), su estado y su batería:
- `[FLOW]`: está cayendo agua;
- `[STBL]`: peso estable;
- `[MOVE]`: el peso se está moviendo;
- `[MODO]`: la BooKoo Mini no está en el modo de solo peso (1).

Con el puente activo (3.7), arriba a la izquierda aparece `BK`: normal mientras se anuncia a la cafetera y en negativo cuando la cafetera está conectada.

Si el display tiene medidor de batería, su icono aparece arriba a la derecha. Se anima mientras carga y parpadea por debajo del 10 %.

### 3.2 Pour-over guiado

El pour-over va por pasos. **Girar el encoder una muesca pasa al paso siguiente** y girar hacia atrás vuelve al anterior y deshace lo que hizo. El peso nunca cambia de paso por su cuenta: si tocas el V60 o la jarra sin querer, no pasa nada. La pantalla dice siempre qué hacer y qué hará el siguiente giro (`GIRA >`).

**Los pasos de pesar** (Vaso, Granos, Server, V60 y Café molido) funcionan todos igual: al entrar, la báscula se pone a 0 sola; pones lo que pide el paso y **girar guarda su peso** y avanza. Si el peso aún se mueve, espera a que se quede quieto (`ESPERA PESO QUIETO...`, `GUARDANDO...`). **1 clic** hace la tara, por si la báscula no estaba a cero o pusiste algo de más.

**La receta se ajusta en el primer paso (`POUR-OVER`)**, a la vista: **dosis**, **ratio** (el agua objetivo es dosis × ratio), **bloom** (el agua del bloom de referencia es dosis × factor), **molienda** (el número del dial de tu molino) y **temperatura del agua**. **1 clic** resalta la dosis y **girar** la ajusta (de 0,5 en 0,5 g); cada clic pasa al siguiente: ratio (de 0,1 en 0,1, de 1:10 a 1:20), bloom (de 0,5 en 0,5, de ×1 a ×4), molienda (de 0,1 en 0,1) y agua (de 1 en 1 °C, de 70 a 100 °C), y el último guarda. **2 clics** también guardan. La receta se recuerda al apagar: el siguiente café empieza con la última.

**Para repetir un buen café**, cada pour-over guarda todo lo que lo define: dosis (la pesada), agua, ratio, bloom, molienda, temperatura del agua, granos y retención del molino, tiempos (bloom, vertidos y drawdown), caudal, yield y, si lo mides, TDS y extracción. La temperatura la pones tú (el aparato no la mide): apunta la de tu hervidor.

| Receta (`POUR-OVER`) | Editando la receta |
| :---: | :---: |
| <img src="docs/img/pantallas/guia/01_listo.png" width="340" alt="Receta: dosis 13 g, ratio 1:17, 221 g de agua, bloom x3 = 39 g, molienda 2,0 y agua a 90 °C; arriba, DOT 100%"> | <img src="docs/img/pantallas/guia/01b_receta.png" width="340" alt="Receta en edición: la molienda resaltada; girar la ajusta"> |

| Paso | Lo que haces | Lo que hace el aparato |
| :--- | :--- | :--- |
| **Pour-over** (receta) | Ajustas la receta si hace falta (1 clic) y giras | Muestra la receta y el agua objetivo |
| **Vaso** | Pones el vaso dosificador vacío y giras | Guarda su peso |
| **Granos** | Echas los granos en el vaso y giras | Pesa los granos, con una barra hacia la dosis (más la retención media del molino, si ya la conoce: `RETENCION MEDIA -0.1g`) |
| **Server** | Quitas el vaso (a moler), pones el server (la jarra) vacío y giras | Guarda su peso y pone la pantalla a 0. Si el vaso sigue encima, pide quitarlo |
| **V60** | Pones el V60 con el filtro ya mojado y giras | Vuelve a poner la pantalla a 0 **sin olvidar el server** |
| **Café molido** | Echas el café molido en el V60 y giras | Pesa el café: es la **dosis real**, y el agua objetivo y el bloom se recalculan con ella. Con los granos pesados, muestra la **retención del molino** (`RET +0.2`: granos − café) |
| **Bloom** | Vierte el bloom y espera | El cronómetro arranca solo con el primer chorro que deja agua. Muestra el caudal y la barra hacia el agua del bloom. Al dejar de verter cuenta el tiempo de espera (`ESPERA 0:32`), sin avisos: tú decides cuándo seguir |
| **Vertidos** | Gira al acabar el bloom y vierte el resto | Medidor de caudal, barra hacia el agua objetivo con los gramos que faltan (`-42`) y los vertidos (`B+2`: bloom y 2 tandas). LED amarillo a 10 g del objetivo y rojo al llegar |
| **Drawdown** | Gira al acabar de verter | Cuenta lo que tarda en bajar el agua |
| **Yield** | Gira cuando deja de gotear y **quita el V60** | Para el cronómetro y guarda el pour-over. Con el V60 fuera, mide la bebida (`YIELD MEDIDO`): el peso menos el server |
| **Resumen** | Míralo | Agua, ratio, yield, vertidos, tiempo de bloom, drawdown y caudal |

**Pesar es opcional.** Vaso, Granos y Café molido se saltan girando con la báscula a ~0 g. Si pones el V60 con el café ya dentro, el paso Café molido marca 0 y también se salta. Sin pesar, la dosis es la de los granos o, si tampoco, la de la receta. Server y V60 no dejan seguir vacíos (`FALTA ...`).

**Retención del molino.** Con un molino de dosis única, lo que entra en el V60 suele ser algo menos que los granos: lo que se queda dentro. Cada pour-over guarda los granos y el café molido, y el paso Granos muestra la **retención media** de los guardados y la suma a la dosis de la barra, para que en el V60 entre la dosis de la receta. Puede salir negativa si el molino suelta café de la vez anterior. Si cambias de molino o lo limpias, *Menú → Borrar retención* la hace empezar de nuevo.

Desde el resumen, **girar** vuelve a la receta para el siguiente café. Si tienes un DiFluid R2 vinculado, antes abre la medida del TDS de este pour-over (3.6); si no quieres medir, **girar otra vez** sale sin medir.

| Vaso | Granos | Server |
| :---: | :---: | :---: |
| <img src="docs/img/pantallas/guia/01c_vaso.png" width="260" alt="Vaso: 50,1 g, pon el vaso vacío; clic tara, girar guarda"> | <img src="docs/img/pantallas/guia/02a_granos.png" width="260" alt="Granos: 15,1 g, retención media -0,1 g; barra hacia 13 g"> | <img src="docs/img/pantallas/guia/02_server.png" width="260" alt="Server: 300 g, pon el server vacío; granos 15,2 g anotados"> |
| **V60** | **Café molido** | **Bloom: vertiendo** |
| <img src="docs/img/pantallas/guia/03_v60.png" width="260" alt="V60: 125 g, pon el V60 mojado; dosis 15 g, 1:16,7 y 251 g de agua"> | <img src="docs/img/pantallas/guia/03b_cafe_molido.png" width="260" alt="Café molido: 15,0 g en el V60, granos 15,2 g, retención +0,2 g"> | <img src="docs/img/pantallas/guia/04_bloom_vertiendo.png" width="260" alt="Bloom: 33,4 g, caudal 4,4 g/s en la zona ideal, barra hacia 45 g"> |
| **Bloom: espera** | **Vertidos** | **Yield** |
| <img src="docs/img/pantallas/guia/05_bloom_espera.png" width="260" alt="Espera del bloom: 0:13"> | <img src="docs/img/pantallas/guia/06_vertidos.png" width="260" alt="Vertidos: 134,6 g, 2,6 g/s, faltan 118 g, bloom y 2 tandas"> | <img src="docs/img/pantallas/guia/10_yield_medido.png" width="260" alt="Yield medido: 215 g, guardado #31"> |
| **Resumen** | **Perfil en vivo (vista 2)** | **Menú** |
| <img src="docs/img/pantallas/guia/11_resumen.png" width="260" alt="Resumen: 250 g de agua, 1:16.5, agua a 90 °C, yield 215 g, bloom y 3 tandas, bloom 0:29, drawdown 0:40, dosis 15,1 g"> | <img src="docs/img/pantallas/guia/12_perfil.png" width="260" alt="Perfil: peso acumulado, barras de caudal, línea del objetivo y fin del bloom"> | <img src="docs/img/pantallas/guia/14_menu.png" width="260" alt="Menú de pour-over: TDS, bolsa #3, café nuevo en #3 y sentido del molino"> |

*Capturas de la demostración `v` y de la báscula simulada del monitor serie ([TECNICO.md](./docs/TECNICO.md#5-monitor-serie-115200)): 15,3 g de granos, 15,1 g de café molido, 250 g de agua, bloom de 45 g y un toque de la tetera durante la espera. En la demo y con la báscula simulada no hay báscula conectada, así que el recuadro de la báscula no aparece.*

**El medidor de caudal** va de 0 a 10 g/s y tiene tres zonas: lento, la **zona ideal de 3,5 a 7,5 g/s** (entre las dos muescas) y demasiado rápido (la barra sale rayada).

**Toques de la tetera:** si el pico de la tetera golpea el filtro, el peso sube y vuelve a donde estaba. El aparato no lo cuenta como vertido ni usa su caudal para el máximo; el perfil cuenta esos toques aparte (`TAP 1`).

**Perfil en vivo** (vista 2): la gráfica del historial, dibujándose. La línea es el agua y las barras, el caudal de cada vertido. La línea punteada horizontal es el agua objetivo y la vertical, el fin del bloom. Empieza con 3 minutos de ancho y se estira si el café tarda más.

**2 clics** hacen la tara del paso en curso sin perder el server. En Bloom, Vertidos o Drawdown, además, vuelven a empezar los vertidos (de nuevo en Bloom). En Café molido, con el café ya en el V60, **ni 1 ni 2 clics tocan la tara** (así no se pierde su peso con el filtro ya mojado): la pantalla recuerda `CAFE GUARDADO: GIRA >`. Con el café en el filtro tampoco se puede volver atrás, y con el agua ya cayendo, una muesca atrás sin querer no deshace el bloom.

**Historial de pour-overs:** *Menú → Pour-overs (n/10)*. Se guardan las **10 últimas** preparaciones, AeroPress incluidas (aparecen como `A<n>`); se conservan al apagar. *Menú → Borrar pour-overs* las borra todas.

- **Gira** para elegir una. La cabecera muestra el número, el agua, el ratio y la duración.
- **1 clic** pasa a la página siguiente: la **gráfica** (la misma que el perfil en vivo), la **ficha** (agua, o granos y retención del molino si se pesaron; dosis y ratio; molienda y temperatura del agua; y vertidos), el gráfico de control si tiene TDS y, al final, **Enviar a Beanconqueror**.
- **2 o 3 clics** para salir.

**Enviar a Beanconqueror:** en la última página del historial, **1 clic**. El aparato apaga el Bluetooth (con el café hecho, la Dot no hace falta), se conecta a tu WiFi y muestra un **código QR**.

1. Escanéalo con la cámara del móvil donde tienes Beanconqueror. Se abre una página del aparato con tus cafés guardados: el elegido y los que aún no enviaste ya vienen marcados.
2. La primera vez, abre *Nombres en tu Beanconqueror* y escribe el método, el molino y el café **como se llaman en tu app**. El móvil los recuerda.
3. Toca **Enviar a Beanconqueror**. La app se abre e importa los cafés: dosis (el café molido pesado), agua, bebida (el yield medido), tiempo, bloom, molienda, temperatura del agua, fecha y la curva de peso. El **TDS y la extracción**, los granos y la retención del molino van en la nota, porque la importación de Beanconqueror aún no tiene campo para ellos. Los cafés quedan marcados como **ENVIADO**.
4. **1 clic** en el aparato para terminar (o se cierra solo a los 3 minutos sin uso). Vuelve el Bluetooth y la Dot se reconecta sola.

| <img src="docs/img/pantallas/guia/15_enviar.png" width="260" alt="Historial, última página: enviar a Beanconqueror el pour-over #22, ya enviado"> | <img src="docs/img/pantallas/guia/16_qr_red_casa.png" width="260" alt="QR con la dirección del aparato en tu WiFi"> | <img src="docs/img/pantallas/guia/17_qr_red_propia.png" width="260" alt="Sin WiFi guardado: QR para unirse a la red TMDOT-8364 del aparato, con su clave"> |
| :---: | :---: | :---: |
| Última página del historial | QR de la página (en tu WiFi) | Red propia: QR para unirse |

<img src="docs/img/pantallas/guia/18_pagina_movil.png" width="600" alt="La página en el móvil: lista de pour-overs con casillas, el #22 marcado como enviado y el botón Enviar a Beanconqueror">

Si el aparato no tiene WiFi guardado (se pone en la [página de actualización](https://jcallano.github.io/Timemore_Dot_OLED/ota/)) o no la encuentra, crea **su propia red**: el primer QR sirve para unirse a ella (también se ven el nombre y la clave) y, al unirse el móvil, sale el QR de la página. Hace falta Beanconqueror 8.8.2 o posterior.

**Trazas:** de cada preparación guiada se guarda también una traza con todas las lecturas de la báscula (10 por segundo) y lo que pasó (pasos, vertidos, toques, yield). Se guardan las 8 últimas y se descargan por USB para analizarlas (ver [TECNICO.md](./docs/TECNICO.md#83-trazas)).

### 3.3 Espresso

*Menú → Modo: Espresso*. El espresso también va guiado, con los mismos controles que el pour-over: girar guarda el peso y avanza, 1 clic tara.

| Paso | Lo que haces | Lo que hace el aparato |
| :--- | :--- | :--- |
| **Espresso** (receta) | Ajustas la receta si hace falta (1 clic) y giras | Muestra dosis, ratio, peso objetivo, tiempo y molienda |
| **Dosificador** | Pones el vaso dosificador vacío y giras | Guarda su peso y lo recuerda (`EL DE SIEMPRE 38.0g`) |
| **Granos** | Echas los granos y giras | Pesa los granos, con una barra hacia la dosis (más la retención media del molino) |
| **Vaso molino** | Quitas el dosificador (a moler), pones el vaso del molino vacío y giras | Guarda su peso. Si el dosificador sigue encima, pide quitarlo |
| **Café molido** | Mueles en el vaso y giras | Pesa el café: es la **dosis real**. Muestra la retención (`RET +0.1`). Desde aquí no se vuelve atrás |
| **Puck** | WDT, tamper y portafiltro puesto; la báscula bajo el grupo. Giras | Recuerda la dosis, la retención y la receta (`18.0 > 36.0g 28S`) |
| **Taza** | Pones la taza y giras | Guarda su peso y pone la pantalla a 0. Sin taza no se sigue |
| **Shot** | El shot (abajo) | La vista del shot |
| **Resumen** | Míralo; girar vuelve a la receta (antes, la medida de TDS si tienes un R2) | Bebida y ratio, dosis y retención, preinfusión, objetivo y tiempo, y goteo tras el corte |

**Los vasos se recuerdan:** el dosificador, el vaso del molino y la taza. Si pones uno que pesa distinto, avisa una vez (`OTRO VASO? GIRA = SI`, `OTRA TAZA? GIRA = SI`): girar otra vez lo confirma. Una dosis muy alejada de la receta también avisa (`DOSIS RARA? GIRA = SI`). Así se detecta, por ejemplo, haber dejado el dosificador en la báscula al poner el vaso del molino.

| Receta | Dosificador | Granos |
| :---: | :---: | :---: |
| <img src="docs/img/pantallas/espresso/e01_receta.png" width="260" alt="Espresso: 18 g, 1:2, 36 g, 28 s, molienda 1,5"> | <img src="docs/img/pantallas/espresso/e02_dosificador.png" width="260" alt="Dosificador: 37,9 g, el de siempre 38,0 g"> | <img src="docs/img/pantallas/espresso/e03_granos.png" width="260" alt="Granos: 17,8 g, barra hacia 18 g"> |
| **Vaso del molino** | **Café molido** | **Puck** |
| <img src="docs/img/pantallas/espresso/e04_vaso_molino.png" width="260" alt="Vaso del molino: 53,8 g, el de siempre 53,9 g"> | <img src="docs/img/pantallas/espresso/e05_cafe_molido.png" width="260" alt="Café molido: 17,8 g, granos 17,9 g, retención +0,1 g"> | <img src="docs/img/pantallas/espresso/e06_puck.png" width="260" alt="Puck: WDT, tamper y portafiltro puesto; báscula bajo el grupo; dosis 18 g"> |
| **Taza** | **Resumen** | |
| <img src="docs/img/pantallas/espresso/e07_taza.png" width="260" alt="Taza: 150 g, pon la taza"> | <img src="docs/img/pantallas/espresso/e11_resumen.png" width="260" alt="Resumen #1: bebida 35,4 g 1:1,98, dosis 17,9 g, preinfusión 7,7 s, objetivo 36 g en 28 s, goteo -0,1 g, corte"> | |

**El shot.** En el paso Shot, la vista principal es la del shot:

```text
1.8G/S    18.0>36.0G 28S     caudal | receta: dosis > peso objetivo, tiempo objetivo
  32.8 G                     peso en la taza
[################   |]       progreso hacia el objetivo; la marca de abajo es el punto de corte
1:1.82     | CASI            ratio actual | estado
PI 8.0S    | 26.6 S          preinfusión | cronómetro del shot
```

**La receta** se ajusta en su paso (1 clic: dosis → ratio → tiempo → molienda → guardar; girar ajusta) o en el menú:
- **Dosis**: café molido, de 0,1 en 0,1 g.
- **Ratio**: `1:2.0` por defecto. El peso objetivo es dosis × ratio (el menú lo muestra: `RATIO 1:2.0=36.0G`). Si pesaste el café, el objetivo sale de la dosis pesada.
- **Tiempo**: el tiempo objetivo del shot, como referencia.
- **Molienda**: el número del dial de tu molino para espresso.

**Un shot:**
1. Al llegar al paso Shot con la taza puesta, la pantalla indica `LISTO` (2 clics vuelven a tarar).
2. **1 clic al pulsar el botón de la cafetera.** El cronómetro arranca y el aparato espera la primera gota (`PI ...`). Cuando cae, muestra la **preinfusión** (`PI 8.0S`): el tiempo desde que pulsaste hasta la primera gota. Es el dato más útil para ajustar la molienda.
   - Si no haces clic, el cronómetro arranca solo con la primera gota (entonces no hay preinfusión: `PI --`).
3. **Sigue la barra.** Unos gramos antes del objetivo aparece `CASI` y el LED se pone **amarillo**; al llegar al punto de corte, `CORTA!` y el LED **rojo**: corta la cafetera.
4. **1 clic al cortar** (con el shot en marcha, 2 clics también cortan: nunca lo cancelan). El aparato espera 3 s (`GOTEO`) para medir lo que sigue cayendo y guarda el shot. Si no haces clic, el shot termina solo cuando deja de caer café.
5. Pasa al **resumen** del shot.

**El punto de corte aprende:** es el peso objetivo menos lo que suele seguir cayendo después de cortar. El aparato lo mide en cada shot cortado a mano o por la cafetera y lo va ajustando. Así, si cortas cuando dice `CORTA!`, la taza acaba en el peso objetivo.

<img src="docs/img/espresso_demo.gif" width="544" alt="Animación de un espresso: clic, preinfusión, flujo, aviso CASI, corte, goteo, shot guardado, gráfica y ficha">

*Un espresso de 18 g a 36 g en la pantalla del aparato, acelerado 2 veces: preinfusión de 8 s, aviso `CASI`, corte, goteo de 1,9 g y resumen.*

**Historial de shots:** *Menú → Shots (n/10)*. Los **10 últimos** shots, aparte de los pour-overs; se conservan al apagar.
- La **gráfica** muestra el peso (línea), el caudal (barras), el peso objetivo (línea punteada horizontal) y la primera gota (línea punteada vertical).
- La **ficha** muestra la bebida y el objetivo, la dosis y el ratio, el tiempo y la preinfusión, y cómo terminó: `CORTE:MANUAL +1.9G` (con lo que cayó después de cortar), `CORTE:CAFETERA` o `FIN AUTOMATICO`.

| En marcha (`CASI`) | Goteo tras cortar | Shot guardado |
| :---: | :---: | :---: |
| <img src="docs/img/pantallas/09_espresso_vista.png" width="260" alt="Espresso en marcha: 32,7 g de 36 g, aviso CASI"> | <img src="docs/img/pantallas/13_espresso_goteo.png" width="260" alt="Tras el corte: GOTEO, 35,4 g"> | <img src="docs/img/pantallas/14_shot_guardado.png" width="260" alt="Shot guardado: 35,9 g, 1:1,99, 27,4 s, preinfusión 8 s"> |
| **Gráfica** | **Ficha** | |
| <img src="docs/img/pantallas/10_shots_grafica.png" width="260" alt="Gráfica del shot: peso, caudal, objetivo y primera gota"> | <img src="docs/img/pantallas/11_shots_ficha.png" width="260" alt="Ficha del shot: 35,9 g, 1:1,99, 27,5 s, preinfusión 8 s, TDS 9,60 % y extracción 19,1 %"> | |

> **Con la Wendougee** (puente activo, 3.7), es la cafetera la que arranca, hace la tara y corta el shot, y el espresso no va guiado. El aparato también guarda esos shots en el historial, en cualquier modo, con la preinfusión medida desde que la cafetera arranca.

### 3.4 AeroPress

*Menú → Modo: AeroPress*. La misma guía que el espresso para la dosis (dosificador, granos, vaso del molino y café molido) y después:

| Paso | Lo que haces | Lo que hace el aparato |
| :--- | :--- | :--- |
| **AeroPress** (receta) | Ajustas la receta si hace falta (1 clic) y giras | Dosis, ratio (agua objetivo), tiempo de infusión, temperatura del agua, molienda y método (`NORMAL` o `INVERT`) |
| Dosificador, granos, vaso del molino, café molido | Como en el espresso | Como en el espresso |
| **Tu taza** | Pones **la taza en la que vas a beber**, vacía y sola, y giras | Guarda su peso (`SIN AEROPRESS 212.7g` si ya la conoce) |
| **AeroPress** | Normal: pones la AeroPress **sobre la taza**, con el café, sin agua. Invertida: **quitas la taza** y pones la AeroPress invertida, con el café. Giras | Pone la pantalla a 0 |
| **Agua** | Viertes el agua y giras al acabar | El cronómetro arranca con el primer agua. Caudal, barra hacia el agua objetivo y lo que falta |
| **Infusión** | Esperas | Cuenta atrás de la infusión, en grande. Al llegar a 0: `A PRENSAR!` |
| **Prensado** | Giras al empezar a prensar y otra vez al oír el siseo | Cuenta el tiempo del prensado (`PRENSA DESPACIO`) |
| **Bebida** | Normal: quitas la AeroPress. Invertida: pones la taza sola. Giras | Mide la bebida (el peso menos la taza) y guarda la AeroPress |
| **Resumen** | Míralo; girar vuelve a la receta (antes, la medida de TDS si tienes un R2) | Agua, ratio y temperatura, bebida, infusión y prensado, dosis y retención |

Las AeroPress se guardan en el historial de pour-overs, marcadas con `A` (`A30`), y tienen su propio perfil de gusto (3.6). Con el agua ya dentro no se vuelve a los pasos anteriores.

| Receta | Tu taza | AeroPress invertida |
| :---: | :---: | :---: |
| <img src="docs/img/pantallas/aeropress/a01_receta.png" width="260" alt="AeroPress: 14 g, 1:15, 210 g, infusión 4:00, 91 °C, molienda 2,5, invertida"> | <img src="docs/img/pantallas/aeropress/a06_taza.png" width="260" alt="Tu taza: 212,8 g, taza de beber vacía, sin AeroPress 212,7 g"> | <img src="docs/img/pantallas/aeropress/a07_aeropress.png" width="260" alt="AeroPress invertida con café, sin taza: 243,8 g"> |
| **Agua** | **Infusión** | **Prensado** |
| <img src="docs/img/pantallas/aeropress/a08_agua.png" width="260" alt="Agua: 89,9 g a 5,8 g/s, faltan 120 g"> | <img src="docs/img/pantallas/aeropress/a09_infusion.png" width="260" alt="Infusión: faltan 3:17, agua 210 g 1:15"> | <img src="docs/img/pantallas/aeropress/a10_prensado.png" width="260" alt="Prensado: 0:01, prensa despacio, infusión 0:58"> |
| **Bebida** | **Resumen** | |
| <img src="docs/img/pantallas/aeropress/a11_bebida.png" width="260" alt="Bebida medida: 185 g, guardada A30"> | <img src="docs/img/pantallas/aeropress/a12_resumen.png" width="260" alt="Resumen A30: agua 210 g 1:15 91 °C, bebida 185 g, infusión 0:58, prensado 0:12, dosis 14 g"> | |

### 3.5 Elegir el modo

| | Pour-over | Espresso | AeroPress |
| :--- | :--- | :--- | :--- |
| Pasos | Vaso, granos, server, V60, café molido, bloom, vertidos, drawdown, yield | Dosificador, granos, vaso del molino, café molido, puck, taza, shot | Dosificador, granos, vaso del molino, café molido, taza, AeroPress, agua, infusión, prensado, bebida |
| Arranque automático | Con el primer chorro, en el paso Bloom | Con la primera gota, en el paso Shot | Con el primer agua |
| Lo que mide | Caudal con zona ideal, bloom, vertidos, drawdown, yield | Preinfusión, corte y goteo | Infusión, prensado y bebida |
| Historial | Pour-overs | Shots | Pour-overs (`A<n>`) |
| Perfil de gusto | V60 | Espresso | AeroPress |

### 3.6 TDS y tu gusto

Con un refractómetro **DiFluid R2** vinculado, al girar en el resumen de cualquier guía se abre la medida del TDS de ese café:

1. **TDS 1/2: cero.** Pon agua del café (la del hervidor, a temperatura ambiente) en el R2 y haz **1 clic**. **Girar** lo salta (por ejemplo, si ya hiciste el cero hoy: la pantalla muestra la fecha del último).
2. **TDS 2/2: la muestra.** Pon el café y haz **1 clic**. El aparato espera a que la temperatura se estabilice y avisa si hay evaporación. Si no quieres medir, **girar** sale sin medir y vuelve a la guía.
3. **¿Cómo sabe?** Valoras el café (agrio ↔ amargo y aguado ↔ intenso) y ves dónde cae en el **gráfico de control**, con una sugerencia (molienda, ratio, bloom o temperatura).

Desde *Menú → TDS (R2)* se puede medir cualquier café del historial: ahí **girar** elige el café.

| TDS 1/2: cero | TDS 2/2: muestra (desde una guía) |
| :---: | :---: |
| <img src="docs/img/pantallas/guia/19_tds_cero.png" width="340" alt="TDS 1/2: cero con el agua del café a temperatura ambiente; 1 clic cero, girar salta"> | <img src="docs/img/pantallas/guia/20_tds_muestra.png" width="340" alt="Muestra del pour-over #30; buscando el R2; girar sale sin medir"> |

**Tu gusto** (*Menú → Tu gusto (IA)*): lo que ha aprendido la red neuronal de tus valoraciones. Hay **tres perfiles: V60, espresso y AeroPress**, cada uno con su punto dulce (girar pasa de uno a otro). Hay dos redes neuronales: una para el filtrado y el espresso y otra para la AeroPress, porque es otro método de extracción. *Menú → Reiniciar gusto* las hace empezar de cero: las valoraciones ya hechas se quedan en el historial, pero dejan de contar para aprender.

| V60 | Espresso | AeroPress |
| :---: | :---: | :---: |
| <img src="docs/img/pantallas/r2/14_tu_gusto_filtrado.png" width="260" alt="Tu gusto V60: EY 20 %, TDS 1,30 %, extracción media, cuerpo medio, 4 cafés"> | <img src="docs/img/pantallas/r2/15_tu_gusto_espresso.png" width="260" alt="Tu gusto espresso"> | <img src="docs/img/pantallas/r2/22_tu_gusto_aeropress.png" width="260" alt="Tu gusto AeroPress: aún no te conozco, parto de la zona SCA"> |

**Bolsas de café.** La molienda que funcionó se recuerda **por bolsa**: *Menú → Bolsa: #N* elige el número de la bolsa en uso (1 a 99), así puedes alternar entre varias bolsas abiertas. Apunta el número en cada bolsa. Si reutilizas un número para granos distintos, *Menú → Café nuevo en #N* hace que la molienda de ese número vuelva a empezar; los cafés anteriores conservan su número de bolsa.

### 3.7 Puente con la Wendougee

Las Wendougee Lita, Lita BA y Data-S con E-Bar o GeeFlow solo aceptan básculas BooKoo. Con el puente activo, el display se presenta ante la cafetera como una báscula **`BOOKOO_SC_U XXXXXX`** y le pasa el peso de la Dot en tiempo real. Sigue conectado a la Dot a la vez.

El puente es **solo para la Dot**. Una BooKoo Mini se conecta directamente a la cafetera; por eso, con *Báscula: MINI*, el puente se apaga y desaparece del menú.

**Activarlo (una sola vez):**
1. *Menú → Puente BooKoo: ON*. El Bluetooth se reinicia y la Dot vuelve a conectarse en unos 2 s. El ajuste se recuerda.
2. En la cafetera: *Machine Settings → Connectivity → Smart Scale → ON → Scan* y elige `BOOKOO_SC_U XXXXXX`.

**Durante el uso:**
- Cuando la cafetera se conecta, el LED se pone **magenta** y la pantalla pasa a la **vista de puente**.
- La cafetera manda en el cronómetro y en la tara: al empezar el shot hace tara y arranca el cronómetro, y lo para al llegar al peso objetivo. La pantalla y la cafetera ven siempre el mismo peso.
- Cada shot se guarda en el **historial de shots** (3.3), con la preinfusión y lo que cayó después del corte. No va al historial de pour-overs.
- Mientras la cafetera está conectada, el display **no entra en reposo**.

**Vista de puente** (se puede volver a ella cambiando de vista, manteniendo pulsado el encoder; es una vista más mientras la cafetera está conectada):

```text
M15MS -58 D15MS -61     enlace con la Máquina y con la Dot: intervalo y señal
  36.4 G       2.1G/S   peso y caudal
               >24.3S   cronómetro ('>' = en marcha)
TX10.0 AGE  4/12    ?1  envíos por segundo, antigüedad del peso, comandos raros
STOP   36.2 +1.4   3S   último STOP: peso al parar y rebase
T+START            28S  comandos anteriores de la cafetera
```

- **TX** debería rondar 10 (un peso por cada lectura de la Dot).
- **AGE** es la antigüedad, en ms, del peso que recibe la cafetera: la del último envío y la máxima del último segundo. Si pasa de 150 ms la línea se invierte: la Dot se ha saltado lecturas o la señal es mala.
- **Rebase**: lo que sigue cayendo en la taza en los 3 s siguientes al `STOP`. Sirve para ajustar el peso objetivo en la cafetera.
- **`?N`**: comandos que la cafetera envió y el display no reconoció. Lo normal es que no aparezca.

Para dejar de usarlo: *Menú → Puente BooKoo: OFF*.

### 3.8 Menú

Se abre con **3 clics**. Gira para moverte y haz 1 clic para elegir. Las opciones cambian con el modo:

| Menú de pour-over (1) | (2) | (3) | (4) |
| :---: | :---: | :---: | :---: |
| <img src="docs/img/pantallas/guia/14_menu.png" width="230" alt="Menú: TDS, bolsa #3, café nuevo en #3, molino+"> | <img src="docs/img/pantallas/guia/14b_menu.png" width="230" alt="Menú: molino+, tu gusto (IA), pour-overs (2/10), modo pour-over"> | <img src="docs/img/pantallas/guia/14c_menu.png" width="230" alt="Menú: brillo alto, idioma español, báscula AUTO, puente BooKoo OFF"> | <img src="docs/img/pantallas/guia/14d_menu.png" width="230" alt="Menú: re-vincular báscula, borrar pour-overs, reiniciar gusto, borrar retención"> |

| Opción | Modo | Qué hace |
| :--- | :--- | :--- |
| **Dosis** | espresso | 5-30 g, de 0,1 en 0,1 g. La de pour-over y AeroPress se ajusta en el primer paso de su guía |
| **Ratio** | espresso | 1:1,0 a 1:4,0; muestra el peso objetivo (3.3) |
| **Tiempo** | espresso | Tiempo objetivo del shot, 10-90 s |
| **Molino** | espresso | El número del dial de tu molino para espresso. Los de pour-over y AeroPress se ponen en su receta |
| **TDS (R2)** | todos | Medir el TDS de un café con el DiFluid R2 (3.6) |
| **Bolsa: #N** | todos | La bolsa en uso, de 1 a 99 (1 clic, girar, 1 clic). Cada bolsa recuerda su mejor molienda (3.6) |
| **Café nuevo en #N** | todos | La bolsa con ese número ya es otro café: su molienda vuelve a empezar. Con confirmación |
| **Molino+** | todos | Hacia dónde muele más grueso tu molino al subir el número |
| **Tu gusto (IA)** | todos | Lo que la red neuronal ha aprendido de tus valoraciones (3.6) |
| **Pour-overs (n/10)** / **Shots (n/10)** | según el modo | Abre el historial (3.2 / 3.3). Las AeroPress van con los pour-overs |
| **Modo** | todos | Pour-over → espresso → AeroPress (3.5). El cursor se queda en esta opción |
| **Brillo** | todos | Bajo / medio / alto |
| **Idioma** | todos | Inglés o español |
| **Báscula** | todos | AUTO / DOT / MINI (1) |
| **Puente BooKoo: ON/OFF** | todos | Puente con la Wendougee (3.7). No aparece con *Báscula: MINI* |
| **Re-vincular basc.** | todos | Olvida las básculas recordadas y busca otra |
| **Borrar pour-overs** / **Borrar shots** | según el modo | Borra el historial del modo, con sus datos (molienda, TDS, sabor). Los números de los cafés no vuelven a empezar. Con confirmación |
| **Reiniciar gusto** | todos | Las redes neuronales y los puntos dulces vuelven a empezar (3.6). Con confirmación |
| **Borrar retención** | todos | La retención media del molino vuelve a empezar, en todos los modos. Con confirmación |
| **Actualizar (BLE)** | todos | Actualizar el firmware por Bluetooth (3.9) |
| **Apagar (sleep)** | todos | Reposo inmediato (3.10) |
| **Salir** | todos | Vuelve al pesaje |

**Las opciones que borran piden confirmación:** el primer clic cambia el texto a `SEGURO? CLIC = SI` y el segundo, en los 4 s siguientes, borra. Girar o esperar lo cancela.

Arriba va lo de cada día (la receta, el historial y el modo) y abajo los ajustes del aparato y las opciones que borran.

### 3.9 Actualización por Bluetooth

El firmware se actualiza desde el navegador, sin cables ni programas.

1. Descarga el archivo **`firmware.ino.bin`** de la [última versión](https://github.com/jcallano/Timemore_Dot_OLED/releases/latest).
2. En el aparato: *Menú → Actualizar (BLE)*. El LED se pone magenta y la pantalla muestra un **PIN** de 6 cifras, distinto cada vez.
3. Abre la página **[jcallano.github.io/Timemore_Dot_OLED/ota](https://jcallano.github.io/Timemore_Dot_OLED/ota/)** con **Chrome o Edge** en el ordenador o con **Chrome en Android**. En iPhone, usa la app **Bluefy**.
4. Elige el archivo, escribe el PIN y pulsa **Actualizar**. En la lista de Bluetooth elige **`TMDot-OTA`**.
5. La pantalla del aparato y la página muestran el progreso. Tarda menos de un minuto. Al terminar, el aparato comprueba el firmware y se reinicia con la versión nueva.

Si algo falla a mitad, no se instala nada: el aparato sigue con el firmware anterior. Solo quien ve el PIN en la pantalla puede actualizarlo.

**1 clic** en el aparato cancela. Sin actividad, sale solo a los 5 minutos.

### 3.10 Ahorro de energía

| Situación | Qué pasa |
| :--- | :--- |
| 2 min sin actividad | La pantalla se atenúa |
| 10 min sin actividad, o *Menú → Apagar* | **Reposo**: pantalla y Bluetooth apagados. Despierta al girar o pulsar el encoder, o con BOOT, y vuelve a conectar con la báscula. No ocurre mientras la Wendougee está conectada, ni mientras está enchufado a un ordenador por USB, ni mientras se carga (o tiene alimentación externa) |
| Batería por debajo de 3,25 V (solo con medidor de batería) | Muestra `BATERIA BAJA / CARGA POR USB-C` y se apaga. Para volver a encenderlo, cárgalo y pulsa el encoder |

Cuentan como actividad tocar el encoder, cualquier cambio de peso en la báscula y tener el cronómetro en marcha.

---

## 4. LED de estado

| Color | Significado |
| :--- | :--- |
| Amarillo intermitente | Buscando o conectando con la báscula |
| Rojo intermitente | Sin báscula |
| Verde | Báscula conectada, sin vertido |
| Cian | Vertido en curso |
| Amarillo fijo | Espresso: cerca del punto de corte (`CASI`). Pour-over: a 10 g del agua objetivo (paso Vertidos) |
| Rojo fijo | Espresso: punto de corte alcanzado, corta ya (`CORTA!`). Pour-over: agua objetivo alcanzada |
| Magenta | Wendougee conectada por el puente (o actualizando el firmware, con su pantalla) |
| Azul fijo | Enviando a Beanconqueror por WiFi (con el QR en pantalla) |
| Destello blanco | Acción confirmada (clic, tara…) |

---

## 5. Problemas frecuentes

| Problema | Qué hacer |
| :--- | :--- |
| Se queda en `BUSCANDO BASCULA` (o `DOT`, o `MINI`) | Comprueba que la báscula está encendida y cerca, y que no está conectada a la app del móvil ni a la cafetera (solo admiten una conexión). Revisa *Menú → Báscula*: con el puente encendido solo se busca la Dot. Si la báscula llegó a conectar pero no mandó peso (recién encendida u ocupada con otra app), el display la aparta **1 minuto** y vuelve a intentarlo solo; *Re-vincular basc.* lo intenta al momento. Si es otra báscula, usa *Re-vincular basc.* |
| Arriba sale `[MODO]` con la BooKoo Mini | La Mini tiene en marcha su propio cronómetro: ponla en el modo de solo peso con sus botones, para que no se tare sola en mitad de una guía |
| La batería de la Dot marca siempre 100 % | Es lo que manda la propia Dot por Bluetooth, y su app marca lo mismo. Se está comprobando cómo baja con el uso |
| Llegué a la pantalla de TDS y no quiero medir | **Girar** sale sin medir (desde el resumen de una guía). Siempre sirven **2 clics** |
| El peso llega con retraso | No debería ocurrir: el display mantiene vacía la cola de la Dot. Si pasa, apaga y enciende la Dot. Para diagnosticarlo, ver [`COLA_DOT_MTU.md`](./docs/COLA_DOT_MTU.md) |
| La cafetera no encuentra `BOOKOO_SC_U` | Comprueba que el puente está en ON (`BK` arriba en las vistas 1-3), que la báscula elegida no es la Mini y que el móvil no tiene abierta una app de básculas BooKoo |
| La línea `AGE` sale invertida a menudo | Acerca el display a la Dot y a la cafetera; aléjalo de routers y microondas |
| La báscula se apaga sola | Revisa su batería (en el recuadro de la barra superior). El display le envía un aviso cada 25 s para que no se apague mientras está conectada (la Mini lo entiende desde su firmware V1.4.3) |
| En espresso no marca la preinfusión (`PI --`) | El shot arrancó solo con la primera gota. Haz 1 clic al pulsar el botón de la cafetera |
| El shot no arranca solo | El arranque con la primera gota solo se arma en el paso Shot (o tras **2 clics**, que vuelven a tarar), para que poner la taza no lo dispare |
| El móvil no abre la página del QR (`ERR_LOCAL_NETWORK_PERMISSION_MISSING`, "¿Quieres conectarte a dispositivos cercanos?") | Android no deja a Chrome entrar en la red local. Toca **Continuar** y **Permitir**. Si no sale la pregunta: *Ajustes → Aplicaciones → Chrome → Permisos → Dispositivos cercanos → Permitir*, y recarga la página. Se hace una sola vez. Si aun así Chrome no la abre, escanea el QR con el lector de **Firefox** (en su barra de direcciones) |
| Beanconqueror dice "Código QR incorrecto" al importar | Tu Beanconqueror es anterior a la **8.8.2**, que es la que trae la importación de preparaciones: actualízalo desde la tienda |
