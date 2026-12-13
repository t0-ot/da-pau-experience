#include <string.h>
#include "engine/utils.h"
#include "engine/storage/highscore.h"
#include "games/snake/snake_logic.h"

void handleDeath(snake_runtime *runtime, rnd_pcg_t *rng) {
    reset_entity(&runtime->snake, 2, runtime->play_width/2, runtime->play_height/2);

    runtime->has_moved = false;
    runtime->last_dir_input = DIR_RIGHT;
    runtime->is_moving = false;
    runtime->normalFruitSet.pointList.amt = 1;
    runtime->pending_growth = 0;
    spawnFruit(runtime->normalFruitSet.pointList,  0, &runtime->snake, runtime->play_width, runtime->play_height, rng);
}

void spawnFruit(Point_list fruitView, int fruitNumber, const Segmented_entity *snake, int spawnWidth, int spawnHeight, rnd_pcg_t *rng) {
    do {
        fruitView.points[fruitNumber].posX = (rnd_pcg_range(rng, 0, spawnWidth-1));
        fruitView.points[fruitNumber].posY = (rnd_pcg_range(rng, 0, spawnHeight-1));
    } while (segmented_collision_with_pointlist(snake, &fruitView, fruitNumber) || collisionCheckOne(&fruitView, &fruitView, 0, fruitNumber));
}

void baseEat(const void *fruit, Segmented_entity *snake, int *pending_growth) {
    (void)snake;

    if (fruit == NULL || pending_growth == NULL)
        return;

    const defaultFruit *data = fruit;
    *pending_growth += data->scoreAmt;
}

static bool shrinkFruitList(fruitData *targetFruitData, uint16_t newAmt) {
    if (targetFruitData == NULL)
        return false;

    targetFruitData->pointList.amt = newAmt;
    return objectPointResize(&targetFruitData->pointList);
}

/**
 * @brief Spawns an additional fruit when the snake reaches a milestone.
 *
 * Checks whether the snake's segment count meets the milestone
 * condition and, if so, adds another fruit to the fruit position list.
 *
 * @param fruitAwardTarget Pointer to the fruit data receiving the new fruit.
 * @param snakeScore Pointer to the snake's segment list.
 * @param play_width Width of the play area.
 * @param play_height Height of the play area.
 */
static bool handleMilestoneFruit(fruitData *fruitAwardTarget, const Segmented_entity *snake, int play_width, int play_height, int pending_segments, rnd_pcg_t *rng) {
    int future_segments = snake->segments.amt + pending_segments;
    int board_capacity = play_width * play_height;

    if (((future_segments - 2) % 10) != 0 ||
        future_segments + fruitAwardTarget->pointList.amt >= board_capacity)
        return true;

    fruitAwardTarget->pointList.amt++;
    if (!objectPointResize(&fruitAwardTarget->pointList)) {
        fruitAwardTarget->pointList.amt--;
        return false;
    }

    spawnFruit(fruitAwardTarget->pointList, fruitAwardTarget->pointList.amt - 1, snake, play_width, play_height, rng);
    return true;
}

bool handleFruitCollision(fruitData *collidedFruitData, Segmented_entity *snakeInfo, int collidedFruitNum, int play_width, int play_height, int *pending_growth, rnd_pcg_t *rng) {
    if (collidedFruitData->spec && collidedFruitData->spec->onEat) {
        collidedFruitData->spec->onEat(collidedFruitData->spec->fruitType, snakeInfo, pending_growth);
    }

    int board_capacity = play_width * play_height;
    int future_segments = snakeInfo->segments.amt + *pending_growth;
    int eaten_idx = collidedFruitNum - 1;

    if (future_segments + collidedFruitData->pointList.amt > board_capacity) {
        int new_amt = board_capacity - future_segments;
        if (new_amt < 0)
            new_amt = 0;

        if (new_amt > 0 && eaten_idx < new_amt) {
            collidedFruitData->pointList.points[eaten_idx] =
                collidedFruitData->pointList.points[collidedFruitData->pointList.amt - 1];
        }

        return shrinkFruitList(collidedFruitData, (uint16_t)new_amt);
    }

    if (!handleMilestoneFruit(collidedFruitData, snakeInfo, play_width, play_height, *pending_growth, rng))
        return false;

    spawnFruit(collidedFruitData->pointList, eaten_idx, snakeInfo, play_width, play_height, rng);
    return true;
}

int hiScoreCounter(int currentScore, int *highestScore) {
    if (currentScore-2 > *highestScore) {
        *highestScore = currentScore-2;
        highscore_save("snake", *highestScore);
    }
    return *highestScore;
}
