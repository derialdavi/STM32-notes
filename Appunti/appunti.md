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