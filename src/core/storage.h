#ifndef DSFL_STORAGE_H
#define DSFL_STORAGE_H

int storage_init(void);
int storage_ok(void);
void storage_block(int on);
void storage_changed(void);
unsigned storage_gen(void);
const char *storage_root(void);
void storage_path(char *out, int outLen, const char *sub);

#endif
