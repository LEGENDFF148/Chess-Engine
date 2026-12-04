#ifndef NNUE_H
#define NNUE_H

void nnue_initialize();
bool nnue_load(const char* path);
bool nnue_ready();
int nnue_evaluate();

extern bool NNUE_USE;
extern char NNUE_EVAL_FILE[260];

#endif
