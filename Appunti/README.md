# La board
La board utilizzata dal corso è la `STM32F407G-DISC1` ![STM32F407G-DISC1 IMAGE](Board.png)
\
Come si può vedere il microcontrollore è l'`STM32F407VGT6` e il processore montato all'interno è l'ARM Cortex-M4 con floating point. La scheda inoltre presenta dei pin di input e output, un oscillatore per fornire il (i?) clock al microcontrollore e una zona per installare o debuggare il codice direttamente sulla board.

# Configurazione base di un progetto con STM32CubeIDE
Creare un nuovo progetto STM32, selezionare la tab `Board Selector` e cercare il nome della board:![Board selector](image.png)
Premere su avanti e configurare un progetto `C` vuoto che compili un eseguibile:
\
![alt text](image-1.png)\
A questo punto ci troviamo davanti a un progetto suddiviso in due cartelle principali:
- `Src`: cartella contenente tutti i file sorgenti del progetto
- `Inc`: cartella contenente tutti i file header del progetto

Nella soluzione possiamo anche vedere altre cartelle che per ora non ci interessano.

Provando a buildare il progetto ci verrà dato un warning, per disasttivarlo (sulla v1.19.0) andare su `Project > Properties > C/C++ Build > Settings > Tool Settings` e impostare `Floating-point unit` a `None` e `Floating-point ABI` a `Software implementation`. Nella v1.20.0 dovrebbe essere più facile mi pare.
\
Ora possiamo buildare il progetto senza problemi

# Struttura del progetto
I file principali su cui ci concentriamo in questa sezione sono i file in `Src`:
- `main.c`: file principale con punto d'entrata del processo
- `syscalls.c`: file contenente alcune implementazioni di chiamate a sistema per la board in questione
- `sysmem.c`: file contenente funzioni di utility per la gestione della memoria della board

Gli altri file presenti nella struttura iniziale del progetto sono principalmente file di configurazione che in questo momento non ci interessano.

# Debuggare il progetto (SWV)
Per scaricare il progetto nella board in modalità debug e mettere l'IDE in modalità debug bisogna prima di tutto collegare la board al PC, poi cliccare sul nome del progetto col tasto destro, poi `Debug As > STM32 C/C++ Application`, una volta premuto si aprirà una schermata di configurazione della modalità debug in cui vanno modificate alcune voci:\
![alt text](image-2.png)

Ora il nostro codice compila ed è presente nella board, però se volessimo vedere delle informazioni non abbiamo nessuno schermo o porta seriale a cui poterci connettere per stampare dati. Ecco a cosa serve il `Serial Wire Viewer`.
> **Nota**: il SWV è una feature dei processori ARM Cortex M3/M4/M7 e superiori, per altri processori il processo è diverso.

All'interno dei processori indicati sopra è presente un pin chiamato `Serial Wire Output (SWO)` che è connesso, nella nostra scheda, all'`ST link V2 DEBUG circuit` connesso a sua volta al nostro PC.\
![alt text](image-3.png)\
All'interno del processore M4 è presente una `Instrumentation Trace Macrocell unit` che supporta `printf` come strumento di debug per tracciare eventi del sistema operativo e generare informazione di esso. Per controllare il microprocessore in modalità debug si usa il `Serial Wire Debug`, ovvero l'interfaccia per avviarlo, stopparlo, leggere i registri... SWD è un protocollo a due fili e ha tre connettori, due per il debug e uno per il tracciamento

`SWD` è parte di di `ARM Debug Interface Specification V5` ed è un'alternativa a `JTAG`. I due cavi fisici di questo protocollo consistono in:
- `SWDIO`: una linea di dati bidirezionale
- `SWCLK`: un clock guidato dall'host

![alt text](image-4.png)

Quando usiamo `printf` all'interno della scheda con questo sistema `SWD`, il microprocessore carica all'interno di un buffer dell'`ITM unit` i dati che vengono che vengono passati poi al `Debug connector` che li fa uscire dal `SWO pin`\
![alt text](image-5.png)

Non è ancora finita prima di poter stampare nell'IDE le informazioni che vogliamo, questo perché quando usiamo `printf` della standard library essa fa una chiamata alla funzione di sistema `_write()` che stampa sullo standard output, che non abbiamo, quindi dobbiamo modificare l'implementazione della `_write()` per stampare le informazioni sulla console di debug: incollare il seguente codice all'interno di `syscalls.c`
```c
/////////////////////////////////////////////////////////////////////////////////////////////////////////
//					Implementation of printf like feature using ARM Cortex M3/M4/ ITM functionality
//					This function will not work for ARM Cortex M0/M0+
//					If you are using Cortex M0, then you can use semihosting feature of openOCD
/////////////////////////////////////////////////////////////////////////////////////////////////////////


//Debug Exception and Monitor Control Register base address
#define DEMCR        			*((volatile uint32_t*) 0xE000EDFCU )

/* ITM register addresses */
#define ITM_STIMULUS_PORT0   	*((volatile uint32_t*) 0xE0000000 )
#define ITM_TRACE_EN          	*((volatile uint32_t*) 0xE0000E00 )

void ITM_SendChar(uint8_t ch)
{

	//Enable TRCENA
	DEMCR |= ( 1 << 24);

	//enable stimulus port 0
	ITM_TRACE_EN |= ( 1 << 0);

	// read FIFO status in bit [0]:
	while(!(ITM_STIMULUS_PORT0 & 1));

	//Write to ITM stimulus port0
	ITM_STIMULUS_PORT0 = ch;
}
```
e modificare `_write()` in modo che non faccia la chiamata a `__io_putchar()` ma a `ITM_SendChar()`
```c
__attribute__((weak)) int _write(int file, char *ptr, int len)
{
  (void)file;
  int DataIdx;

  for (DataIdx = 0; DataIdx < len; DataIdx++)
  {
    //__io_putchar(*ptr++);
	ITM_SendChar(*ptr++);
  }
  return len;
}
```
Ora i dati vengono trasmessi sulla porta seriale numero 0 dell'`ITM unit` e per leggerli dall'IDE bisogna andare su `Window > Show View > SWV > SWV ITM Data Console` ed eseguendo il codice potremmo vedere le informazioni.

# Memory mapping
In questa sezione analiziamo com'è suddivisa la memoria usata dal microprocessore `STM32F407x`. Per prima cosa bisogna sapere che la larghezza dei bus del processore ARM Cortex M4 è di 32 bit, quindi può generare $2^{32}$ indirizzi di memoria diversi: da `0x00000000` a `0xFFFFFFFF`. Il microprocessore quindi mappa le sue periferiche in indirizzi di memoria che sono in questo range.

Ora, la suddivisione della memoria del microprocessore è molto lunga e se si vuole avere una visione completa, leggere la sezione `2.3 Memory map` del reference manual ([versione online](https://github.com/Meta-Team/Datasheets/blob/master/STM32F4/STM32F4xx%20Reference%20Manual.pdf)), qua metto alcune regioni tra le più importanti:
- `AHB1`: parte dall'indirizzo `0x40020000` e finisce all'indirizzo `0x40040000`, contiene, tra le altre cose, le porte `GPIO`;
- `APB2`: parte dall'indirizzo `0x40010000` e finisce all'indirizzo `0x40016BFF`, contiene, tra le altre cose, le interfacce `SPI`, `USART` e `ADC`;
- `APB1`: parte dall'indirizzo `0x40000000` e finisce all'indirizzo `0x40007FFF`, contiene, tra le altre cose, il `DAC` e gli `UART`.

# Bus interface
Per capire al meglio il funzionamento dei bus del nostro microcontrollore `STM32F407VGT6` è utile guardare l'immagine presente nel datasheet nella sezione `3 Functional overview`:\
![alt text](image-6.png)\
Da questa immagine possiamo vedere che il processore ha tre tipi di bus:
- `D-BUS` per trasferire dati
- `I-BUS` per trasferire istruzioni
- `S-BUS` system bus

Questa è un'implementazione del processore, quindi è il microcontrollore che si deve preoccupare di connettere i bus alle zone di memoria corrette. Non solo, il processore ha anche dei constraint per l'utilizzo dei dati del bus.

All'interno, il Cortex M4 è fatto così:\
![alt text](image-7.png)

Possiamo vedere, come si legge anche dal [reference manual](https://github.com/ArmstrongSubero/ARM-TM4C/blob/master/Datasheet%20and%20Documents/ARM%20Cortex%20M4%20Technical%20Reference%20Manual.pdf), che il processore ha tre interfacce `AHB`, usate per i tre bus descritti prima, e una `APB`.
Sempre dal reference manual, sezione `2.3.1 Bus interfaces`, possiamo anche leggere che le informazioni che passano dai vari bus devono essere prese da specifiche zone di memoria:
- `I-BUS` (`ICode memory interface`): i dati devono essere presi dalla zona di memoria `0x00000000`-`0x1FFFFFFC`;
- `D-BUS` (`DCode memory interface`): i dati devono essere presi dalla zona di memoria `0x00000000`-`0x1FFFFFFF`;
- `S-BUS` (`System interface`): i dati devono essere presi dalla zona di memoria `0x20000000`-`0xDFFFFFFF` e `0xE0100000`-`0xFFFFFFFF`.

Sapendo che nel microcontrollore le istruzioni del nostro programma partono da `0x08000000` allora sappiamo che i dati costanti e le istruzioni del programma vengono fetchate dal DCode e ICode memory interfaces, invece per accedere alle periferiche viene usata la System interface.

In altre parole, nel nostro microprocessore l'`I-BUS` e il `D-BUS` sono usati per accedere alla memoria flash (read-only) e il S-BUS per accedere alla SRAM e alle periferiche. Notiamo che alcune periferiche sono direttamente collegati all'`AHB`, come le `GPIO` ports, altre invece passano attraverso un convertitore che trasforma il protocollo da `AHB` a `APB`, che è un protocollo più lento.

Ad ogni modo tra il processore e i bus vediamo, anche all'interno del processore stesso, una `bus matrix`. Questo è un dispositivo che permette la comunicazione tra i master con gli slaves, che nel nostro microcontroller è gestita così:\
![alt text](image-8.png)\
Dove vediamo i cerchi all'interno della matrice, vuol dire che il dispositivo (master) può comunicare con la periferica (slave).
In particolare, questa matrice è chiamata `Multi-AHB Matrix`.

# Clocks
I clock sono dispositivi che servono per sincronizzare le operazioni del processore. Nella scheda `STM32F407G-DISC1` esistono diversi tipi di clock, i principali sono:
- `SYSCLK`
- `HCLK`
- `PCLK1`
- `PCLK2`

Il `SYSCLK` può essere guidato da tre risorse:
- `HSI` oscillator clock (Resistor Condensor oscillator, interno al microcontrollore, simula il crystal clock)
- `HSE` oscillator clock (crystal oscillator, esterno al microcontrollore)
- `PLL` clock (phase locked loop, interno al microcontrollore)

I `PCLKx` sono i clock che servono per attivare le periferiche collegate agli `APB`. Senza attivare i clock delle periferiche, esse non possono essere utilizzate. Di default i clock delle periferiche sono disattivati per risparmiare energia. Per usare una determinata periferica bisogna sapere a quale clock è collegata e attivarlo, guardando quali bit cambiare dal reference manual

# Vector table
La vector table è un vettore contenente i puntatori a funzioni handler di eccezioni e interrupt. Si può trovare nella sezione `12.2 External interrupt/event controller (EXTI)`. Le funzioni handler che hanno come `Type of priority` il valore `settable` possono essere sovrascritte. Andiamo a capire meglio com'è implementato il vettore tramite il file `Startup/startup_stm32f407vgtx.s`: nella sezione `.isr_vector` troviamo appunto il vettore con il nome delle funzioni handler e subito sotto possiamo trovare delle implementazioni weak di esse. Se vogliamo modificarle, basta creare una funzione con lo stesso nome che non prende parametri in input e non restituisce niente. Ad esempio se vogliamo sovrascrivere l'handler `USART3_IRQHandler` basta fare:
```c
void USART3_IRQHandler(void)
{
	// code to handle the interrupt
}
```

Nella seguente immagine si può vedere che andando a guardare la zona di memoria della vector table, nella posizione dove viene salvato l'handler dell'`USART3 global interrupt` è salvata la posizione della nostra nuova funzione.\
![alt text](image-9.png)

# Interrupt design
Cerchiamo di capire come funziona un interrupt all'interno del microcontrollore. Supponiamo di voler gestire l'interrupt di un bottone. Utilizziamo il bottone integrato nella scheda `STM32F407G-DISC1` `B1 USER`. Come prima cosa dobbiamo vedere com'è collegato il bottone al microcontrollore: dall'user manual della board vediamo, nella sezione `7.5 Push-buttons`, che il bottone in questione è collegato ai pin `GPIO PORT A` numero 0. Guardando lo schematic della board, possiamo vedere che il bottone è collegato in questo modo:
\
![alt text](image-10.png)
\
Questo ci dice che il circuito manda un segnale ground quando il pulsante è alzato e manda un segnale 1 quando è premuto.

Ad ogni modo, ora dobbiamo capire come il pin manda un interrupt al processore. Per farlo dobbiamo guardare la sezione `12.2.5 External interrupt/event line mapping`\
![alt text](image-11.png)\
Possiamo vedere che tutti i pin `GPIO` con lo stesso numero sono collegati a un rispettivo mutex. L'output di questo mutex è un bit che fa parte dell'`EXTI`. Come si vede dalla seguente immagine, l'`EXTI` è collegato all'`APB` bus e va direttamente all'`NVIC`\
![alt text](image-12.png)\
Questo vuol dire che alcune periferiche, non tutte, mandano gli interrupt all'`EXTI` e non direttamente all'`NVIC`. Ad esempio, come abbiamo visto prima, i pin `GPIO` mandano segnali di interrupt attraverso l'`EXTI`. Una cosa da notare è che, essendo molti pin collegati a multiplexer, possiamo leggere un solo pin, tra quelli collegati allo stesso multiplexer, alla volta.

Ad ogni modo possiamo vedere dall'immagine che l'`EXTI` contiene diversi registri, ognuno per impostare diverse modalità di interrupt. Per capire meglio cosa fa ogni registro, leggere la sezione `12.3 EXTI registers`. Vediamone qualcuno:
- `Interrupt mask register (EXTI_IMR)`: indica da quale linea è stato richiesto l'interrupt, ad esempio il bit numero 0 controlla la linea `EXTI0`. Di default tutti i bit sono a 0, quindi nessuno manda segnali all'`NVIC`
- `Rising trigger selection register (EXTI_RTSR)`: questo registro controlla l'edge detection, cioè manda un segnale di interrupt solo quando il segnale passa da low a high. Anche in questo caso, il numero del bit indica il numero della linea `EXTI`, ad esempio se si vuole impostare l'input del pulsante `USER` solo nel momento della pressione di esso, allora va settato il bit numero zero di questo registro, siccome sappiamo che quel pulsante è collegato al pin `GPIO A0` che comunica gli interrupt sulla linea `EXTI0`
- `Falling trigger selection register (EXTI_FTSR)`: uguale a quello sopra ma al contrario, ovvero quando il segnale passa da high a low
- `Pending register (EXTI_PR)`: questo registro segna che un evento da una specifica linea è accaduto, ad esempio: configuriamo il pulsate User in raise mode. Quando premiamo il pulsate, il bit numero 0 del pending register diventerà 1 (il bit è il numero zero perché comunica sulla linea `EXTI0`). Questo vuol dire che l'evento è accaduto. Tuttavia l'`EXTI` non ripulisce il bit al termine dell'operazione, ma va fatto dal programmatore, inviando in quel bit il valore 1.

# GPIO
I GPIO sono pin di un microcontrollore che possono essere usati come input o output.
Il controllo della funzione che prende un pin è gestito da dei registri a runtime dal microcontrollore.

Questo lo schema di un pin generico:\
![](image-13.png)\
Ogni pin può essere input o output, in caso di input l'enable line deve essere impostata ad 1, così da disattivare l'output buffer.

I pin, oltre che input e output possono anche essere impostati come `analog mode` o `alternate function mode`.

## Output mode
Impostando l'enable line a 0, attiviamo l'output mode e il suo buffer, disattivando l'input buffer.
All'interno l'output buffer è fatto così:\
![](image-14.png)\
Il transistor T1 (PMOS) chiude il circuito quando riceve uno zero, al contrario il transistor T2 (NMOS) chiude il circuito quando riceve un uno, per cui, essendoci un inverter all'inizio del buffer, mandando un uno si attiva il T1 che prende energia da source e la spedisce fuori, invece mandando uno zero si attiva il T2 che è attaccato al ground, quindi spedisce zero.\
![](image-15.png)![](image-16.png)

### Tipi di output
Ci sono principalmente due modalità di output: `push-pull` e `open-drain`.
`Push-pull` è la modalità di default dell'output mode ed è quella appena descritta sopra.
`Open-drain` invece differisce dal push-pull togliendo il transistor PMOS (T1)
![](image-17.png)
In questo schema, settando l'NMOS a 1 verrà inviato il ground, disattivandolo invece il GPIO non è connesso né alla corrente né al ground, quindi il pin può assumere il valore o di LOW o di high impedance (floating).
Praticamente può settarlo a gound ma non può mai settarlo a HIGH

## Input mode
Al contrario dell'output mode, impostando l'enable line a 1 si attiva l'input buffer e si disattiva l'output buffer.
La struttura di un input buffer è molto simile a quella dell'output buffer, ma girata: il gate è connesso al pin e il drain è connesso al microprocessore.
![](image-18.png)
Allo stesso modo dell'output, nell'input il T2 si attiva quando riceve un uno, quindi quando al pin arriva uno zero, e il T1 si attiva quando riceve uno zero, quindi quando al pin arriva un uno

### Tipi di input
Ci sono generalmente tre tipi di input: `high impedance`, `pull-up` e `pull-down`.

`High impedance` è quando si lascia un pin non connesso né alla corrente né al ground, lasciandolo floating (stato indeterminato) finché non modificato da un qualcosa di esterno.
![](image-19.png)

`Pull-up` imposta di default il pin ad HIGH usando un pull-up resistor:
![](image-20.png)
Come si vede in questa immagine è stata messa una sorgente con una resistenza che imposta ad 1 sempre il pin, a meno che non venga modificato dall'esterno.

`Pull-down` funziona al contrario, usando però il ground:
![](image-21.png)

## Analog mode
Alcuni dei pin possono essere classificati come analoghi, questo vuol dire che sono connessi a dei ADC (analog-to-digital converter) che convertono il valore analogo in un voltaggio che lo rappresenta.
In un analog pin i pull-up/down resistors sono disattivati

## Alternate function mode
Un pin può anche essere settato per avere ulteriori funzionalità come USART, I2C, eccetera.

## GPIO registers
- `GPIO port mode register (GPIOx_MODER)`: registro utilizzato per settare la modalità di utilizzo del pin. Ogni coppia di bit controlla la modalità d'uso di un pin, ad esempio i bit 0 e 1 controllano il pin 0, i bit 2 e 3 controllano il pin 1...\
![alt text](image-22.png)\
Le modalità sono settate nel seguente modo:
   - `00`: Input (reset state)
   - `01`: General purpose output mode
   - `10`: Alternate function mode
   - `11`: Analog mode

- `GPIO port output type register (GPIOx_OTYPER)`: serve per settare l'$i$-esimo pin in una certa modalità di output:
   - `0`: setta l'$i$-esimo bit in push-pull
   - `1`: setta l'$i$-esimo bit in open-drain
![alt text](image-23.png)

- `GPIO port output speed register (GPIOx_OSPEEDR)`: setta la velocità di output di un pin. Come per il mode register, ogni coppia gestisce un pin:
   - `00`: Low speed
   - `01`: Medium speed
   - `10`: High speed
   - `11`: Very high speed

- `GPIO port pull-up/pull-down register (GPIOx_PUPDR)`: serve per settare il tipo di input. Ogni coppia di bit gestisce un pin con i seguenti valori:
   - `00`: No pull-up, pull-down
   - `01`: Pull-up
   - `10`: Pull-down
   - `11`: Reserved

- `GPIO port input data register (GPIOx_IDR)`: serve per leggere il valore di un pin in input mode. I bit sono read only

- `GPIO port output data register (GPIOx_ODR)`: serve per scrivere e leggere su un pin in output mode

- `GPIO alternate function low register (GPIOx_AFRL)` e `GPIO alternate function high register (GPIOx_AFRH)`: servono per settare l'eventuale alternate function del pin.
Per vedere tutte le funzionalità alternative di ogni pin, guardare la tabella `9 Alternate function mapping` in sezione `4 Pinouts and pin description` del datasheet del microcontrollore.

## GPIO Interrupt/Events
I pin GPIO possono scatenare degli interrupt o degli events.
La differenza fondamentale è che un interrupt cambia il flusso di esecuzione di un processo, mentre un event può "svegliare" il processo e farlo continuare da dove era rimasto.

Per gestire gli interrupt ed events è necessario configurare almeno due periferiche, `EXTI` e `SYSCFG`. L'`EXTI` è un componente che, collegato all'`NVIC`, gestisce gli interrupt ed event che arrivano da pin GPIO, senza però sapere da quale porta:
![alt text](image-24.png)\
dove i pin sono collegati in questo modo
![alt text](image-25.png)\
Per specificare la porta GPIO abbiamo bisogno del `SYSCFG`.
`SYSCFG` quattro registri `EXTICRx` che vanno utilizzati in base a quale porta e pin si vuole utilizzare:
![alt text](image-26.png)\
Ogniuno di questi registri può essere configurato per "ascoltare" un interrupt/event per tutte le porte per degli specifici pin.
Ad esempio se voglio abilitare l'interrupt del pin 5 della porta B, devo andare ad attivare il, sapendo che ogni `EXTICRx` può configurare 4 pin per ogni porta, devo andare a configurare il registro `EXTICR2` e attivare il secondo bit.
Invece per il pin 14 della porta E dovrò configurare il registro `EXTICR4` attivando il bit 5.

Inoltre, va anche configurato l'IRQ per la linea, basandosi sulla tabella 62 del reference manual.