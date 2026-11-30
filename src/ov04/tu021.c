/*
 * OV04 original TU 21: 0x00aa3d40..0x00aa4248 (5 functions)
 */
#include "common.h"
#include "ov04/option_state.h"
#include "ov04/tu021.h"
#include "ov04/tu007.h"

/* Puts time into the best times of stage and returns its row, -1 when it is not among the five best. */
s16 bestTimeInsert(s16 stage, s16 time)
{
    s32 i;
    s16 row = -1;

    for (i = 0; i < 5; i++) {
        if (time < gOptionWords.bestTimeFrames[stage][i] || gOptionWords.bestTimeFrames[stage][i] == -1) {
            row = i;
            break;
        }
    }
    if (row != -1) {
        for (i = 4; i > row; i--) {
            gOptionWords.bestTimeFrames[stage][i] = gOptionWords.bestTimeFrames[stage][i - 1];
        }
        gOptionWords.bestTimeFrames[stage][row] = time;
    }
    return row;
}

/* As bestTimeInsert, for a score. */
s16 bestScoreInsert(s16 stage, s16 score)
{
    s32 i;
    s16 row = -1;

    for (i = 0; i < 5; i++) {
        if (score > gOptionWords.bestScores[stage][i] || gOptionWords.bestScores[stage][i] == -1) {
            row = i;
            break;
        }
    }
    if (row != -1) {
        for (i = 4; i > row; i--) {
            gOptionWords.bestScores[stage][i] = gOptionWords.bestScores[stage][i - 1];
        }
        gOptionWords.bestScores[stage][row] = score;
    }
    return row;
}

/* Writes the best times of stage over the digits of text, dashes where there is none. */
void bestTimesFormat(s16 stage, char *text, s16 length)
{
    s32 i;
    s32 j;
    s16 parts[2]; /* seconds and hundredths */

    for (i = 0; i < 5; i++) {
        s16 time = gOptionWords.bestTimeFrames[stage][i];

        if (time == -1) {
            for (j = 0; j < 3; j++) {
                text[gBestTimesDigitOffsets[i][j]] = text[gBestTimesDigitOffsets[i][j] + 1] = '-';
            }
        } else {
            s32 minutes = time / 1800;

            parts[0] = time / 30 % 60;
            parts[1] = (f32) (time % 30) / 30.0f * 100.0f;
            text[gBestTimesDigitOffsets[i][0]] = minutes / 10 + '0';
            text[gBestTimesDigitOffsets[i][0] + 1] = minutes % 10 + '0';
            text[gBestTimesDigitOffsets[i][1]] = parts[0] / 10 + '0';
            text[gBestTimesDigitOffsets[i][1] + 1] = parts[0] % 10 + '0';
            text[gBestTimesDigitOffsets[i][2]] = parts[1] / 10 + '0';
            text[gBestTimesDigitOffsets[i][2] + 1] = parts[1] % 10 + '0';
        }
    }
}

/* As bestTimesFormat, for the scores. */
void bestScoresFormat(s16 stage, char *text, s16 length)
{
    s32 i;
    s32 j;

    for (i = 0; i < 5; i++) {
        s32 score = gOptionWords.bestScores[stage][i];

        if (score == -1) {
            for (j = 0; j < 4; j++) {
                text[gBestScoresDigitOffsets[i] + j] = '-';
            }
        } else {
            text[gBestScoresDigitOffsets[i]] = score / 1000 % 10 + '0';
            text[gBestScoresDigitOffsets[i] + 1] = score / 100 % 10 + '0';
            text[gBestScoresDigitOffsets[i] + 2] = score / 10 % 10 + '0';
            text[gBestScoresDigitOffsets[i] + 3] = score % 10 + '0';
        }
    }
}

/* Clears the best times and scores of every stage. */
void bestRecordsClear(void)
{
    s32 stage;
    s32 row;

    for (stage = 0; stage < 100; stage++) {
        for (row = 0; row < 5; row++) {
            gOptionWords.bestTimeFrames[stage][row] = -1;
            gOptionWords.bestScores[stage][row] = -1;
        }
    }
}
