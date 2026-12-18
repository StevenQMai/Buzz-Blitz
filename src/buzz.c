// ============================================
// The buzz class file
//
// Copyright 2026 Georgia Tech. All rights reserved.
// The materials provided by the instructor in this course are for
// the use of the students currently enrolled in the course.
// Copyrighted course materials may not be further disseminated.
// This file must NOT be made publicly available anywhere.
//==================================================================


#include "buzz.h"

void buzz_init (Buzz * b)
{

    // TODO (done): Implement
    // 1. Set starting and previous coordinates for your buzz player 
    b->loc_x = 5;
    b->loc_y = 5;
    b->loc_x_prev = b->loc_x;
    b->loc_y_prev = b->loc_y;

    // 2. Set starting lives, score, and attack energy
    b->score = 0;
    b->lives = 1;
    b->attack_energy = 0;
    b->gravity_timer = 0;
    b->gravity_skip_autofall = 0;
    b->facing = 0;
}
