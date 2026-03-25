/* DriverLib Includes */
#include <ti/devices/msp432p4xx/driverlib/driverlib.h>

/* Standard Includes */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* HAL and Application includes */
#include <Application.h>
#include <HAL/HAL.h>
#include <HAL/Timer.h>

//lcd includes
#include <ti/grlib/grlib.h>

// Non-blocking check. Whenever Launchpad S1 is pressed, LED1 turns on.
static void InitNonBlockingLED() {
  GPIO_setAsOutputPin(GPIO_PORT_P1, GPIO_PIN0);
  GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P1, GPIO_PIN1);
}

// Non-blocking check. Whenever Launchpad S1 is pressed, LED1 turns on.
static void PollNonBlockingLED() {
  GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
  if (GPIO_getInputPinValue(GPIO_PORT_P1, GPIO_PIN1) == 0) {
    GPIO_setOutputHighOnPin(GPIO_PORT_P1, GPIO_PIN0);
  }
}

/**
 * The main entry point of your project. The main function should immediately
 * stop the Watchdog timer, call the Application constructor, and then
 * repeatedly call the main super-loop function. The Application constructor
 * should be responsible for initializing all hardware components as well as all
 * other finite state machines you choose to use in this project.
 *
 * THIS FUNCTION IS ALREADY COMPLETE. Unless you want to temporarily experiment
 * with some behavior of a code snippet you may have, we DO NOT RECOMMEND
 * modifying this function in any way.
 */
void Init_LCD(void) {
    Crystalfontz128x128_Init();
    Crystalfontz128x128_SetOrientation(LCD_ORIENTATION_UP);
}
int main(void) {
  // Stop Watchdog Timer - THIS SHOULD ALWAYS BE THE FIRST LINE OF YOUR MAIN
  WDT_A_holdTimer();

  // Initialize the system clock and background hardware timer, used to enable
  // software timers to time their measurements properly.
  InitSystemTiming();

  // Initialize the main Application object and HAL object
  HAL hal = HAL_construct();
  Application app = Application_construct();
  InitGraphics(&hal.g_sContext);
  // Do not remove this line. This is your non-blocking check.
  InitNonBlockingLED();
  InitBoard(&app);
  // Main super-loop! In a polling architecture, this function should call
  // your main FSM function over and over
  while (true) {
    // Do not remove this line. This is your non-blocking check.
    PollNonBlockingLED();
    HAL_refresh(&hal);
    Application_loop(&app, &hal);
    displayBoard(&hal,app.boardMask,9,10,&app);
  }
}

/**
 * A helper function which increments a value with a maximum. If incrementing
 * the number causes the value to hit its maximum, the number wraps around
 * to 0.
 */
uint32_t CircularIncrement(uint32_t value, uint32_t maximum) {
  return (value + 1) % maximum;
}

/**
 * The main constructor for your application. This function should initialize
 * each of the FSMs which implement the application logic of your project.
 *
 * @return a completely initialized Application object
 */
Application Application_construct() {
  Application app;

  // Initialize local application state variables here!
  app.baudChoice = BAUD_9600;
  app.firstCall = true;
  app.state=SELECTING;
  app.previousChar='6';
  app.previousCharType='0';
  app.totalMines=3;
  app.flags=app.totalMines;
  return app;
}

/**
 * The main super-loop function of the application. We place this inside of a
 * single infinite loop in main. In this way, we can model a polling system of
 * FSMs. Every cycle of this loop function, we poll each of the FSMs one time,
 * followed by refreshing all inputs to the system through a convenient
 * [HAL_refresh()] call.
 *
 * @param app_p:  A pointer to the main Application object.
 * @param hal_p:  A pointer to the main HAL object
 */
void Application_loop(Application* app_p, HAL* hal_p) {
  // Restart/Update communications if either this is the first time the
  // application is run or if BoosterPack S2 is pressed (which means a new
  // baudrate is being set up)
  if (Button_isTapped(&hal_p->boosterpackS2) || app_p->firstCall) {
    Application_updateCommunications(app_p, hal_p);
  }

  if (UART_hasChar(&hal_p->uart)) {
    // The character received from your serial terminal
    char rxChar = UART_getChar(&hal_p->uart);
    if(rxChar=='z'){
        if(app_p->state==FLAGGING){app_p->state=SELECTING;}else{app_p->state=FLAGGING;}
    }
    char txChar = Application_interpretIncomingChar(rxChar);

    // Only send a character if the UART module can send it
    if (UART_canSend(&hal_p->uart)) UART_sendChar(&hal_p->uart, txChar);
    if(txChar=='L'&&app_p->previousCharType=='N'){
        if(app_p->state==SELECTING){
            runSelecting(app_p,app_p->previousChar,rxChar);
        }else{
            runFlagging(app_p,app_p->previousChar,rxChar);
        }
    }
    app_p->previousChar=rxChar;
    app_p->previousCharType=txChar;
  }
}

/**
 * Updates which LEDs are lit and what baud rate the UART module communicates
 * with, based on what the application's baud choice is at the time this
 * function is called.
 *
 * @param app_p:  A pointer to the main Application object.
 * @param hal_p:  A pointer to the main HAL object
 */
void displayBoard(HAL* hal_p, char board[9][10], size_t rows, size_t cols,Application* app_p) {
    size_t row;//no idea why theese need to be explicitly declared it just yells at me if i dont
    size_t col;
    int y;
    char rowString[10];
    Graphics_clearDisplay(&hal_p->g_sContext);
    rowString[0] = '-';
    for (col = 0; col < cols; col++) {
        rowString[col+1] = 'A'+col;
    }
    rowString[cols + 1] = '\0';
    Graphics_drawString(&hal_p->g_sContext, (int8_t*)rowString, -1, 0, 0, false);
    for (row = 0; row < rows; row++) {
        rowString[0] = '0' + row;
        for (col = 0; col < cols; col++) {
            rowString[col + 1] = board[row][col];
        }
        rowString[cols + 1] = '\0';
        y = (row+1) * Graphics_getStringHeight(&hal_p->g_sContext);
        Graphics_drawString(&hal_p->g_sContext, (int8_t*)rowString, -1, 0, y, false);
    }
    if(app_p->state==FLAGGING){
        Graphics_drawString(&hal_p->g_sContext, "flagging, Flags left: "+app_p->flags, -1, 0, y+1, false);
    }else{
        Graphics_drawString(&hal_p->g_sContext, "Selecting", -1, 0, y+1, false);
    }
}
void Application_updateCommunications(Application* app_p, HAL* hal_p) {
  // When this application first loops, the proper LEDs aren't lit. The
  // firstCall flag is used to ensure that the
  if (app_p->firstCall) {
    app_p->firstCall = false;
  }

  // When BoosterPack S2 is tapped, circularly increment which baud rate is
  // used.
  else {
    uint32_t newBaudNumber =
        CircularIncrement((uint32_t)app_p->baudChoice, NUM_BAUD_CHOICES);
    app_p->baudChoice = (UART_Baudrate)newBaudNumber;
  }
  // Start/update the baud rate according to the one set above.
  UART_SetBaud_Enable(&hal_p->uart, app_p->baudChoice);

  // Based on the new application choice, turn on the correct LED.
  // To make your life easier, we recommend turning off all LEDs before
  // selectively turning back on only the LEDs that need to be relit.
  // -------------------------------------------------------------------------
  LED_turnOff(&hal_p->launchpadLED2Red);
  LED_turnOff(&hal_p->launchpadLED2Green);
  LED_turnOff(&hal_p->launchpadLED2Blue);

  // TODO: Turn on all appropriate LEDs according to the tasks below.
  switch (app_p->baudChoice) {
    // When the baud rate is 9600, turn on Launchpad LED Red
    case BAUD_9600:
      LED_turnOn(&hal_p->launchpadLED2Red);
      break;

    // TODO: When the baud rate is 19200, turn on Launchpad LED Green
    case BAUD_19200:
        LED_turnOn(&hal_p->launchpadLED2Green);
        break;

    // TODO: When the baud rate is 38400, turn on Launchpad LED Blue
    case BAUD_38400:
        LED_turnOn(&hal_p->launchpadLED2Blue);
      break;

    // TODO: When the baud rate is 57600, turn on all Launchpad LEDs
    // (illuminates white)
    case BAUD_57600:
        LED_turnOn(&hal_p->launchpadLED2Red);
        LED_turnOn(&hal_p->launchpadLED2Green);
        LED_turnOn(&hal_p->launchpadLED2Blue);
      break;

    // In the default case, this program will do nothing.
    default:
      break;
  }

}

/**
 * Interprets a character which was incoming and returns an interpretation of
 * that character. If the input character is a letter, it return L for Letter,
 * if a number return N for Number, and if something else, it return O for
 * Other.
 *
 * @param rxChar: Input character
 * @return :  Output character
 */
char Application_interpretIncomingChar(char rxChar) {
  // The character to return back to sender. By default, we assume the letter
  // to send back is an 'O' (assume the character is an "other" character)
  char txChar = 'O';

  // Numbers - if the character entered was a number, transfer back an 'N'
  if (rxChar >= '0' && rxChar <= '9') {
    txChar = 'N';
  }

  // Letters - if the character entered was a letter, transfer back an 'L'
  if ((rxChar >= 'a' && rxChar <= 'z') || (rxChar >= 'A' && rxChar <= 'Z')) {
    txChar = 'L';
  }

  return (txChar);
}

void InitGraphics(Graphics_Context *g_sContext_p) {
    Init_LCD();
    Graphics_initContext(g_sContext_p,
                         &g_sCrystalfontz128x128,
                         &g_sCrystalfontz128x128_funcs);
    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_YELLOW);
    Graphics_setBackgroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);
    Graphics_setFont(g_sContext_p, &g_sFontCmtt16);
    Graphics_clearDisplay(g_sContext_p);
}
void InitBoard(Application* app_p){
    int row;
    int col;
    for (row = 0; row < 9; row++) {
            for (col = 0; col < 10; col++) {
                app_p->boardMask[row][col] = '?';
                app_p->trueBoard[row][col] = '0';
            }
    }
    int i;
    bool top,bottom,left,right;
    for(i=0;i<3;i++){
        top=false;
        bottom=false;
        left=false;
        right=false;
        row=rand()%9;
        col=rand()%10;
        if(app_p->trueBoard[row][col]=='X'){
            i--;
            continue;
        }
        app_p->trueBoard[row][col]='X';
        if(row==0){top=true;}
        if(row==8){bottom=true;}
        if(col==0){left=true;}
        if(col==9){right=true;}
        if(!top){
            if(!left){
                if( app_p->trueBoard[row-1][col-1]!='X'){ app_p->trueBoard[row-1][col-1]++;}
            }
            if( app_p->trueBoard[row-1][col]!='X'){ app_p->trueBoard[row-1][col]++;}
            if(!right){
                if( app_p->trueBoard[row-1][col+1]!='X'){ app_p->trueBoard[row-1][col+1]++;}
            }
        }
        if(!left){
           if(app_p->trueBoard[row][col-1]!='X'){app_p->trueBoard[row][col-1]++;}
        }
        if(!right){
           if(app_p->trueBoard[row][col+1]!='X'){app_p->trueBoard[row][col+1]++;}
        }
        if(!bottom){
            if(!left){
                 if(app_p->trueBoard[row+1][col-1]!='X'){app_p->trueBoard[row+1][col-1]++;}
            }
            if(app_p->trueBoard[row+1][col]!='X'){app_p->trueBoard[row+1][col]++;}
            if(!right){
                 if(app_p->trueBoard[row+1][col+1]!='X'){app_p->trueBoard[row+1][col+1]++;}
            }
        }
    }
}
void unMask(Application* app_p,int row, int col){
    if(app_p->boardMask[row][col]!='?'){
        return;
    }
    if(app_p->trueBoard[row][col]=='0'){
        int top=false;
        int bottom=false;
        int left=false;
        int right=false;
        if(row==0){top=true;}
        if(row==8){bottom=true;}
        if(col==0){left=true;}
        if(col==9){right=true;}
        app_p->boardMask[row][col]=app_p->trueBoard[row][col];
        if(!top){
            if(!left){unMask(app_p,row-1,col-1);}
            unMask(app_p,row-1,col);
            if(!right){unMask(app_p,row-1,col+1);}
        }
        if(!left){unMask(app_p,row,col-1);}
        if(!right){unMask(app_p,row-1,col+1);}
        if(!bottom){
            if(!left){unMask(app_p,row+1,col-1);}
            unMask(app_p,row+1,col);
            if(!right){unMask(app_p,row+1,col+1);}
        }
    }else{
       app_p->boardMask[row][col]=app_p->trueBoard[row][col];
    }
}
void flag(Application* app_p, int row, int col){

    if(app_p->boardMask[row][col]=='?'){
        if(app_p->flags>0){
           app_p->boardMask[row][col]='F';
           app_p->flags--;
        }
    }else if(app_p->boardMask[row][col]=='F'){
        app_p->boardMask[row][col]='?';
        app_p->flags++;
    }

}
void runSelecting(Application* app_p,char rowChar, char colChar){
    int row = -1;
    int col = -1;
    if (rowChar >= '1' && rowChar <= '9') {
        row = rowChar - '1';
    }else{
        return;
    }
    if (colChar >= 'a' && colChar <= 'j') {
        col = colChar - 'a';
    }else if (colChar >= 'A' && colChar <= 'J') {
        col = colChar - 'A';
    }else{
        return;
    }
    unMask(app_p, row, col);
}
void runFlagging(Application* app_p,char rowChar, char colChar){
    int row = -1;
        int col = -1;
        if (rowChar >= '1' && rowChar <= '9') {
            row = rowChar - '1';
        }else{
            return;
        }
        if (colChar >= 'a' && colChar <= 'j') {
            col = colChar - 'a';
        }else if (colChar >= 'A' && colChar <= 'J') {
            col = colChar - 'A';
        }else{
            return;
        }
        flag(app_p, row, col);
}

