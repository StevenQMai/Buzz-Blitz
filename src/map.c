// ============================================
// The Map class file
//
// Copyright 2026 Georgia Tech. All rights reserved.
// The materials provided by the instructor in this course are for
// the use of the students currently enrolled in the course.
// Copyrighted course materials may not be further disseminated.
// This file must NOT be made publicly available anywhere.
//==================================================================


#include "map.h"

// #include "globals.h"
// #include "graphics.h"
#define MHF_NBUCKETS 97

/**
 * The Map structure. This holds a HashTable for all the MapItems, along with
 * values for the width and height of the Map.
 */
struct Map {
    HashTable* items;
    int w, h;
};

#define NUM_MAPS 1
#define MAX_MAP_PANELS 10
#define BLANK_WIDTH 5

static Map maps[NUM_MAPS];
static int active_map;
static int map_x_start;
static int map_x_end;
static bool map_panels[MAX_MAP_PANELS][MAP_PANEL_HEIGHT][MAP_PANEL_WIDTH]; // Track which panels have been generated
static int map_panel_used = 0; // Track how many panels have been used
static int map_difficulty = 1; // 0 easy, 1 normal, 2 hard

void map_set_difficulty(int level) {
    if (level < 0) level = 0;
    if (level > 2) level = 2;
    map_difficulty = level;
}

// lower = more loot spawns
// higher = rarer
static int should_spawn_loot_on_panel_append(void) {
    if (map_difficulty == 0) return (rand() % 2) == 0;
    if (map_difficulty == 1) return (rand() % 3) == 0;
    return (rand() % 4) == 0;
}

/**
 * The first step in HashTable access for the map is turning the two-dimensional
 * key information (x, y) into a one-dimensional unsigned integer.
 * This function should uniquely map (x,y) onto the space of unsigned integers.
 */
static unsigned XY_KEY(int X, int Y) {
    
    // TODO (done): Implement 
    // Hint: Think about how you accessed location in Project 1
    // 1. Return the 1-D xy key
    return (Y * map_width() + X); // row * columns + horizontal offset
}

/**
 * This is the hash function actually passed into createHashTable. It takes an
 * unsigned key (the output of XY_KEY) and turns it into a hash value (some
 * small non-negative integer).
 */
unsigned map_hash(unsigned key) {
    
    // TODO (done): Implement 
    // Hint: what math operator can be used as an easy way to hash a key?
    
    // 1. Use MHF_NBUCKETS as part of your hash function
    unsigned int hashed_key = key % MHF_NBUCKETS;
    // 2. Return the hashed key
    return hashed_key;
}

/**
 * Initializes the map, using a hash_table, setting the width and height.
 */
void map_init() {
    // TODO (done): Implement
    if (get_active_map()->items != NULL) {
        destroyHashTable(get_active_map()->items);
        get_active_map()->items = NULL;
    }

    // 1. Set width & height for your map
    active_map = 0;
    maps->w = 52;
    maps->h = MAP_PANEL_HEIGHT;
    map_x_start = 0;
    map_x_end = 0;
    map_panel_used = 0;

    // 2. Create hashtable for its items
    maps->items = createHashTable(map_hash, MHF_NBUCKETS);

    bool new_panel1[MAP_PANEL_HEIGHT][MAP_PANEL_WIDTH] = {
        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
        {0,0,1,0,0,0,0,0,0,0,0,0,1,0,0},
        {0,0,1,0,0,0,0,0,0,0,0,0,1,0,0},
        {0,0,0,0,0,1,1,1,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,1,0,0,1,0,0,0,0},
        {0,1,0,0,0,0,0,1,0,0,1,0,0,0,0},
        {0,1,0,0,0,0,0,0,0,0,0,0,0,1,0},
        {0,0,0,0,1,1,0,0,0,0,0,1,1,0,0},
        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    };
    bool new_panel2[MAP_PANEL_HEIGHT][MAP_PANEL_WIDTH] = {
        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
        {0,1,0,0,0,0,1,0,0,0,0,1,0,0,0},
        {0,1,0,0,0,0,1,0,0,0,0,1,0,0,0},
        {0,0,0,1,1,0,0,0,0,0,1,1,0,0,0},
        {0,0,0,0,1,0,0,1,1,0,0,0,0,1,0},
        {0,0,0,0,0,0,0,1,0,0,0,0,0,1,0},
        {0,1,0,0,0,0,0,1,0,0,0,0,0,0,0},
        {0,1,0,0,1,0,0,0,0,1,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    };
    add_map_panel(new_panel1);
    add_map_panel(new_panel2);
}

/**
 * Adds the given panel to map's list of panels.
 */
void add_map_panel(bool panel[MAP_PANEL_HEIGHT][MAP_PANEL_WIDTH]) {
    // TODO (done): Implement
    // 1. Add the panel to the map panels data structure (map_panels)
    if (map_panel_used >= MAX_MAP_PANELS) return; //error check
    
    // loop until at desired panel and add to map_panels
    for (int row = 0; row < MAP_PANEL_HEIGHT; row++) {
        for (int col = 0; col < MAP_PANEL_WIDTH; col++) {
            map_panels[map_panel_used][row][col] = panel[row][col];
        }
    }
    map_panel_used++;
}

/**
 * Adds a random panel to the end of the map.
 */
void append_random_panel() {
    // TODO (done): Implement

    if (map_panel_used == 0) return;
    
    // 1. Randomly select a panel from the map panels data structure (map_panels)
    int random_panel = rand() % map_panel_used;

    // 2. Randomly decide whether to flip/rotate the panel (or not at all)
    int mode = rand() % 4; // 0: none, 1: hflip, 2: vflip, 3: rotate180

    // 3. Add the panel to the end of the map with the decided alteration
    for (int row = 0; row < MAP_PANEL_HEIGHT; row++) {
        for (int col = 0; col < MAP_PANEL_WIDTH; col++) {
            int source_row = row;
            int source_col = col;
            if (mode == 1) source_col = MAP_PANEL_WIDTH - 1 - col;
            else if (mode == 2) source_row = MAP_PANEL_HEIGHT - 1 - row;
            else if (mode == 3) {
                source_row = MAP_PANEL_HEIGHT - 1 - row;
                source_col = MAP_PANEL_WIDTH - 1 - col;
            }
            int x = (map_x_end + col) % map_width();
            if (map_panels[random_panel][source_row][source_col]) add_wall(x, row, HORIZONTAL, 1);
            else map_erase(x, row);
        }
    }

    if (map_difficulty == 2) {
        for (int extra_wall = 0; extra_wall < 4; extra_wall++) {
            int col = rand() % MAP_PANEL_WIDTH;
            int row = 1 + (rand() % (MAP_PANEL_HEIGHT - 2));
            int x = (map_x_end + col) % map_width();
            if (get_current(x, row) == NULL) {
                add_wall(x, row, HORIZONTAL, 1);
            }
        }
    }

    // randomly add 2 nectar items to each new panel
    for (int n = 0; n < 2; n++) {
        if (!should_spawn_loot_on_panel_append()) continue;
        int col = rand() % MAP_PANEL_WIDTH;
        int row = 1 + (rand() % (MAP_PANEL_HEIGHT - 2));
        int x = (map_x_end + col) % map_width();
        if (!get_current(x, row)) add_nectar(x, row);
    }

    // randomly add 2 heal items to each new panel
    for (int h = 0; h < 2; h++) {
        if (!should_spawn_loot_on_panel_append()) continue;
        int col = rand() % MAP_PANEL_WIDTH;
        int row = 1 + (rand() % (MAP_PANEL_HEIGHT - 2));
        int x = (map_x_end + col) % map_width();
        if (!get_current(x, row)) add_heal(x, row);
    }

    // randomly add 2 poison items to each new panel
    for (int p = 0; p < 2; p++) {
        if (!should_spawn_loot_on_panel_append()) continue;
        int col = rand() % MAP_PANEL_WIDTH;
        int row = 1 + (rand() % (MAP_PANEL_HEIGHT - 2));
        int x = (map_x_end + col) % map_width();
        if (!get_current(x, row)) add_poison(x, row);
    }

    // randomly add 1 gravity orb to each new panel
    for (int g = 0; g < 1; g++) {
        if (map_difficulty == 0) {
            if ((rand() % 3) != 0) continue;
        } else if (map_difficulty == 1) {
            if ((rand() % 2) != 0) continue;
        } else {
            if ((rand() % 4) != 0) continue;
        }
        int col = rand() % MAP_PANEL_WIDTH;
        int row = 1 + (rand() % (MAP_PANEL_HEIGHT - 2));
        int x = (map_x_end + col) % map_width();
        if (!get_current(x, row)) add_gravity_orb(x, row);
    }

    // randomly add 2 spiders to each new panel
    for (int sp = 0; sp < 2; sp++) {
        if (!should_spawn_loot_on_panel_append()) continue;
        int col = rand() % MAP_PANEL_WIDTH;
        int row = 1 + (rand() % (MAP_PANEL_HEIGHT - 2));
        int x = (map_x_end + col) % map_width();
        if (!get_current(x, row)) {
            add_spider(x, row, rand() % 2);
        }
    }

    // spiderwebs randomly added to each new panel
    if (should_spawn_loot_on_panel_append()) {
        int web_len = 2 + (rand() % 4);
        int web_row = 1 + (rand() % (MAP_PANEL_HEIGHT - 2));
        int col_start = rand() % MAP_PANEL_WIDTH;
        for (int web_index = 0; web_index < web_len; web_index++) {
            int col = (col_start + web_index) % MAP_PANEL_WIDTH;
            int x = (map_x_end + col) % map_width();
            if (get_current(x, web_row) == NULL) {
                add_spiderweb(x, web_row);
            }
        }
    }

    map_x_end = (map_x_end + MAP_PANEL_WIDTH) % map_width();

    // 4. Add blank space after the panel
    for (int col = 0; col < BLANK_WIDTH; col++) {
        int x = (map_x_end + col) % map_width();
        for (int row = 0; row < MAP_PANEL_HEIGHT; row++) map_erase(x, row);
    }

    // 5. Update any variables you need to keep track of for the map end
    map_x_end = (map_x_end + BLANK_WIDTH) % map_width();
}

/**
 * Returns the leftmost column of the map currently being drawn on the screen.
 */
int get_map_start() {
    //  TODO (done): Implement
    // 1. Return the starting x coordinate of the map
    return map_x_start;
}

/**
 * Increments the starting x coordinate of the map.
 */
void increment_map_start() {
    // TODO (done): Implement
    // 1. Increment the starting x coordinate of the map (map_x_start)
    map_x_start = (map_x_start + 1) % map_width();
}

/**
 * Returns the distance between the starting and ending x coordinates of the map.
 */
int diff_map_start_end() {
    // TODO (done): Implement
    // 1. Return the distance between the starting and ending x coordinates of the map
    int distance = map_x_end - map_x_start;
    if (distance < 0) distance += map_width();
    return distance;
}

/**
 * Returns a pointer to the active map.
 */
Map* get_active_map() {
    return &maps[active_map];
}

/**
 * Sets the active map to map m, where m is the index of the map to activate.
 * Returns a pointer to the new active map.
 */
Map* set_active_map(int m) {
    active_map = m;
    return &maps[active_map];
}

/**
 * Returns the map m, regardless of whether it is the active map. This function
 * does not change the active map.
 */
Map* get_map(int m) {
    return &maps[m];
}

/**
 * Print the active map to the serial console.
 */
void print_map() {
    char lookup[] = {'W', 'D', 'P', 'A', 'K', 'N', 'H', 'S', 'B', 'O', 'G', 'T', 'm'};
    Map* map = get_active_map();
    printf("Current map start: %d, end: %d\n", get_map_start(), (get_map_start() + diff_map_start_end()) % map_width());    
    printf(" ");
    for (int i = get_map_start(); i < get_map_start() + diff_map_start_end(); i++) {
        printf("%d", (i%map_width())%10);
    }
    printf("\n");
    for(int j = 0; j < map->h; j++) {
        for (int i = get_map_start(); i < get_map_start() + diff_map_start_end(); i++) {
            if (i == get_map_start()) {
                printf("%d", j%10);
            }

            MapItem* item = (MapItem*)getItem(map->items, XY_KEY(i%map_width(), j));
            if (item && item->type >= 0
                && item->type < (int)(sizeof(lookup) / sizeof(lookup[0]))) {
                printf("%c", lookup[item->type]);
            }
            else printf(" ");
        }
        printf("\r\n");
    }
}

/**
 * Returns width of active map
 */
int map_width() {

    // TODO (done): Implement  
    // Hint 1 for this and below functions: use another function to get the current active map
    // Hint 2: check the struct of a map item
    return get_active_map()->w;
    
}

/**
 * Returns height of active map
 */
int map_height() {
    // TODO (done): Implement
    return get_active_map()->h;
}

/**
 * Returns the area of the active map
 */
int map_area() {
    
    // TODO (done): Implement  
    // HINT: You have the width and height to compute area
    return get_active_map()->w * get_active_map()->h;
}

/**
 * Returns MapItem at current coordinate location
 */
MapItem* get_current(int x, int y) {
    
    // TODO (done): Implement  
    // 1. Get map item
    unsigned current_coordinates = XY_KEY(x, y);
    // 2. Return the item
    return (MapItem*)getItem(get_active_map()->items, current_coordinates);
}

/**
 * Returns the MapItem immediately above the given location.
 */
MapItem* get_north(int x, int y) {
    // TODO (done): Implement
    // 1. Get map item 
    unsigned current_coordinates = XY_KEY(x, y - 1);
    // 2. Return the item
    return (MapItem*)getItem(get_active_map()->items, current_coordinates);
}

/**
 * Returns the MapItem immediately below the given location.
 */
MapItem* get_south(int x, int y) {
    
    // TODO (done): Implement 
    // 1. Get map item
    unsigned current_coordinates = XY_KEY(x, y + 1);
    // 2. Return the item
    return (MapItem*)getItem(get_active_map()->items, current_coordinates);
}

/**
 * Returns the MapItem immediately right the given location.
 */
MapItem* get_east(int x, int y) {
    
    // TODO (done): Implement 
    // 1. Get map item
    unsigned current_coordinates = XY_KEY(x + 1, y);
    // 2. Return the item
    return (MapItem*)getItem(get_active_map()->items, current_coordinates);
}

/**
 * Returns the MapItem immediately left the given location.
 */
MapItem* get_west(int x, int y) {
   
    // TODO (done): Implement 
    // 1. Get map item
    unsigned current_coordinates = XY_KEY(x - 1, y);
    // 2. Return the item
    return (MapItem*)getItem(get_active_map()->items, current_coordinates);
}

/**
 * Erase current location map item
 */
void map_erase(int x, int y) {
    
    // TODO (done): Implement  
    // 1. Get current location map item
    MapItem* item = (MapItem*)removeItem(get_active_map()->items, XY_KEY(x, y));
    if (item) {
        // 2. Free current location map item if it exists
        if (item->data) free(item->data); 
        free(item);
    }
}

/**
 * Adds a wall to the map starting at (x,y) in the given direction and of the given length.
 */
void add_wall(int x, int y, int dir, int len) {
    for(int i = 0; i < len; i++) {
        MapItem* w1 = (MapItem*) malloc(sizeof(MapItem));
        w1->type = WALL;
        w1->draw = draw_wall;
        w1->walkable = false;
        w1->data = NULL;
        unsigned key = (dir == HORIZONTAL) ? XY_KEY(x+i, y) : XY_KEY(x, y+i);
        void* val = insertItem(get_active_map()->items, key, w1);
        if (val) free(val); // If something is already there, free it
    }
}

/**
 * Adds a nectar item to the map at (x,y).
 */
void add_nectar(int x, int y) {
    MapItem* w1 = (MapItem*) malloc(sizeof(MapItem));
    w1->type = NECTAR;
    w1->draw = draw_nectar;
    w1->walkable = true;
    w1->data = NULL;
    void* val = insertItem(get_active_map()->items, XY_KEY(x, y), w1);
    if (val) free(val); // If something is already there, free it
}

/**
 * Adds the buzz character to the map at (x,y).
 */
void add_buzz(int x, int y) {
    MapItem* w1 = (MapItem*) malloc(sizeof(MapItem));
    w1->type = BUZZ;
    w1->draw = draw_buzz;
    w1->walkable = false;
    w1->data = NULL;
    void* val = insertItem(get_active_map()->items, XY_KEY(x, y), w1);
    if (val) free(val); // If something is already there, free it
}

/**
 * Adds a heal item to the map at (x,y).
 */
void add_heal(int x, int y) { // code to add a heal item
    MapItem* w1 = (MapItem*) malloc(sizeof(MapItem));
    w1->type = HEAL;
    w1->draw = draw_heal;
    w1->walkable = true;
    w1->data = NULL;
    void* val = insertItem(get_active_map()->items, XY_KEY(x, y), w1);
    if (val) free(val); // If something is already there, free it
}

/**
 * Adds a poison item to the map at (x,y).
 */
void add_poison(int x, int y) { // code to add a poison
    MapItem* w1 = (MapItem*) malloc(sizeof(MapItem));
    w1->type = POISON;
    w1->draw = draw_poison;
    w1->walkable = true;
    w1->data = NULL;
    void* val = insertItem(get_active_map()->items, XY_KEY(x, y), w1);
    if (val) free(val); // If something is already there, free it
}

/**
 * Adds a stinger item to the map at (x,y).
 */
void add_stinger(int x, int y) { // code to add a simple stinger
    MapItem* w1 = (MapItem*) malloc(sizeof(MapItem));
    w1->type = STINGER;
    w1->draw = draw_stinger;
    w1->walkable = true;
    w1->data = NULL; // Keep it simple, no destination data needed
    void* val = insertItem(get_active_map()->items, XY_KEY(x, y), w1);
    if (val) free(val); // If something is already there, free it
}

/**
 * Adds a gravity orb item to the map at (x,y).
 */
void add_gravity_orb(int x, int y) {
    MapItem* w1 = (MapItem*) malloc(sizeof(MapItem));
    w1->type = GRAVITY_ORB;
    w1->draw = draw_gravity_orb;
    w1->walkable = true;
    w1->data = NULL;
    void* val = insertItem(get_active_map()->items, XY_KEY(x, y), w1);
    if (val) free(val);
}

void add_spider_with_state(int x, int y, int mode, int hp, int step_sign) {
    MapItem* w1 = (MapItem*) malloc(sizeof(MapItem));
    w1->type = SPIDER;
    w1->draw = draw_spider;
    w1->walkable = true;
    SpiderData* spider_data = (SpiderData*) malloc(sizeof(SpiderData));
    if (hp < 1) {
        hp = 1;
    }
    if (hp > 2) {
        hp = 2;
    }
    spider_data->hp = hp;
    spider_data->mode = mode & 1;
    spider_data->step_sign = (step_sign < 0) ? -1 : 1;
    w1->data = spider_data;
    void* val = insertItem(get_active_map()->items, XY_KEY(x, y), w1);
    if (val) {
        MapItem* old = (MapItem*) val;
        if (old->data) {
            free(old->data);
        }
        free(old);
    }
}

void add_spider(int x, int y, int mode) {
    add_spider_with_state(x, y, mode, 2, 1);
}

void add_spiderweb(int x, int y) {
    MapItem* w1 = (MapItem*) malloc(sizeof(MapItem));
    w1->type = SPIDERWEB;
    w1->draw = draw_spiderweb;
    w1->walkable = true;
    w1->data = NULL;
    void* val = insertItem(get_active_map()->items, XY_KEY(x, y), w1);
    if (val) {
        MapItem* old = (MapItem*) val;
        if (old->data) {
            free(old->data);
        }
        free(old);
    }
}
