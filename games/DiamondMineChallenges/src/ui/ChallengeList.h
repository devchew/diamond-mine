#pragma once
#include <stdint.h>

// The list of challenges, over the whole screen: what each one asks for, its stars and records.
void openChallengeList(); // stops the run; the mine stays as it is
bool challengeListOpen();
void updateChallengeList();
void drawChallengeList();
void closeChallengeList(); // to the mine on the plot

// The look of it, for other lists: the frame of the `i`th row on screen, returns its y; the stars (STAR_*) in a row;
// the arrows for more rows above and below.
int drawListRow(uint8_t i, bool selected);
void drawStars(int y, uint8_t stars);
void drawListArrows(bool up, bool down);
