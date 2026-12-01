#include <stdint.h>
#include <stdlib.h>
#include "engine/utils.h"


//TODO: Replace ease with raylib equivalent in reasings.h
float ease(float time, float startValue, float change, float duration) {
     time /= duration / 2;
     if (time < 1)  {
          return change / 2 * time * time + startValue;
     }

     time--;
     return -change / 2 * (time * (time - 2) - 1) + startValue;
}

bool objectPointResize(Point_list *data) {
    if (data == NULL)
        return false;

    if (data->amt == 0) {
        free(data->points);
        data->points = NULL;
        return true;
    }

    if ((size_t)data->amt > SIZE_MAX / sizeof(Point))
        return false;

    Point *temp = realloc(data->points, data->amt * sizeof(Point));
    if (temp == NULL)
        return false;

    data->points = temp;
    return true;
}

int calc_point_dist(const Point *current_coord, const Point *target_coord) {
    int diff_x = abs(current_coord->posX - target_coord->posX);
    int diff_y = abs(current_coord->posY - target_coord->posY);

    return (diff_x+diff_y)*10;
}

int collisionCheckOne(const Point_list *objView1, const Point_list *objView2, int countFrom, int checkIndexObj2) {
    for (int i = countFrom; i < objView1->amt; i++) {
        if (objView1 == objView2 && i == checkIndexObj2)
            continue;
        if (objView1->points[i].posX == objView2->points[checkIndexObj2].posX && objView1->points[i].posY == objView2->points[checkIndexObj2].posY)
            return i+1;
    }
    return 0;
}

int collision_check_both(const Point_list *objView1, const Point_list *objView2, int countFrom) {
    for (int i = countFrom; i < objView1->amt; i++) {
        for (int j = 0; j < objView2->amt; j++) {
            if (objView1->points[i].posX == objView2->points[j].posX && objView1->points[i].posY == objView2->points[j].posY)
                return i+1;
        }
    }
    return 0;
}
