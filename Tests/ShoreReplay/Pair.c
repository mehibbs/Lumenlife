// Run.ps1 makes a private copy with one substitution at birth. Keep the
// same binding during reconstruction. Never read a binding from disk.
static unsigned char fixturePair=1;
void fixture_second_pair(int enabled){fixturePair=enabled?2:1;}
#include <LumenCore.c>
