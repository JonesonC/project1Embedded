/*
 * Application.h
 *
 *  Created on: Dec 29, 2019
 *      Author: Matthew Zhong
 *  Supervisor: Leyla Nazhand-Ali
 */

#ifndef APPLICATION_H_
#define APPLICATION_H_

#include <HAL/HAL.h>

typedef enum{
    FLAGGING,
    SELECTING
} State;
struct _Application {
  // Put your application members and FSM state variables here!
  // =========================================================================
  UART_Baudrate baudChoice;
  bool firstCall;
  char trueBoard[9][10];
  char boardMask[9][10];
  State state;
  char previousChar;
  char previousCharType;
  int totalMines;
  int flags;
};
typedef struct _Application Application;

// Called only a single time - inside of main(), where the application is
// constructed
Application Application_construct();

// Called once per super-loop of the main application.
void Application_loop(Application* app, HAL* hal);

// Called whenever the UART module needs to be updated
void Application_updateCommunications(Application* app, HAL* hal);

// Interprets an incoming character and echoes back to terminal what kind of
// character was received (number, letter, or other)
char Application_interpretIncomingChar(char);

// Generic circular increment function
uint32_t CircularIncrement(uint32_t value, uint32_t maximum);

#endif /* APPLICATION_H_ */


void InitGraphics(Graphics_Context *g_sContext_p);

void InitBoard(Application* app_p);

void displayBoard(HAL* hal_p, char board[9][10], size_t rows, size_t cols,Application* app_p);
void runSelecting(Application* app_p,char rowChar, char colChar);
void runFlagging(Application* app_p,char rowChar, char colChar);
