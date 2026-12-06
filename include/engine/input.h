#ifndef ENGINE_INPUT_H
#define ENGINE_INPUT_H

extern unsigned int g_keysHeld;
extern unsigned int g_keysPressed;
extern const char g_cheatCodeStrings[14][8];

void Input_PollKeys(void);
void Input_ClearPressedKeys(void);
int CheatCode_CheckInput(const char *history);
void CheatCode_EvaluateAndApply(void *cheatState);
void CheatCode_PushKey(void *cheatState, char key);

#endif
