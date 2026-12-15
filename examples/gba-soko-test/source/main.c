
#include <gba_console.h>
#include <gba_video.h>
#include <gba_interrupt.h>
#include <gba_systemcalls.h>
#include <gba_input.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scoph.h"    
#include "game_bin.h"
#include <gba_dma.h>
#include "tileset.h"

// #include <gba_timers.h>

// static void perf_timer_init(void) {
//     REG_TM0CNT_H = 0;
//     REG_TM1CNT_H = 0;
//     REG_TM0CNT_L = 0;
//     REG_TM1CNT_L = 0;
//     // 32-bit cycle counter @ 16.78 MHz (2^24 cycles/sec)
//     REG_TM1CNT_H = TIMER_START | TIMER_COUNT;
//     REG_TM0CNT_H = TIMER_START;
// }

// static u32 cycles_to_ms(u32 cycles) {
//     return (u32)(((unsigned long long)cycles * 1000ULL) >> 24);
// }

// static u32 perf_cycles(void) {
//     u16 hi1 = REG_TM1CNT_L;
//     u16 lo  = REG_TM0CNT_L;
//     u16 hi2 = REG_TM1CNT_L;
//     if (hi1 != hi2) {
//         lo  = REG_TM0CNT_L;
//         hi1 = hi2;
//     }
//     return ((u32)hi1 << 16) | (u32)lo;
// }



#define BUILD_NUM 11


ScophIntrp *ttt;
ScophPlayerChoices player_choices;

static const char *scoph_err_name(ScophError code) {
  static const char *names[] = {
    "Ok", "BadJson", "LoadFailed", "MissingChild",
    "MissingLayerOnSrc", "MissingLayerOnDest", "MissingNodeId",
    "NoOutcome", "AlreadyStarted", "HasntStarted", "BadLink",
    "BadPlayerChild", "NoChoices", "BadChoice"
  };
  int idx = (int)code;
  if (idx >= 0 && idx < (int)(sizeof(names) / sizeof(names[0]))) {
    return names[idx];
  }
  return "Unknown";
}

static void scoph_diagnose_err(const ScophIntrp *intrp, int line, ScophError code) {
  const char *tmp = NULL;
  ScophError b_main = scoph_get_board_cell(intrp, "main", &tmp, 0, 0);
  ScophError b_trgt = scoph_get_board_cell(intrp, "trgt", &tmp, 0, 0);
  ScophError b_fake = scoph_get_board_cell(intrp, "__none__", &tmp, 0, 0);

  iprintf("\x1b[1;1H\x1b[KErr(%d): %d %s", line, (int)code, scoph_err_name(code));
  iprintf("\x1b[2;1H\x1b[Kbrd m:%d t:%d miss:%d",
          (int)b_main, (int)b_trgt, (int)b_fake);
}

#define TRY(s)                                                                 \
  do {                                                                         \
    ScophError code = (s);                                                     \
    if (code) {                                                                \
      scoph_diagnose_err(ttt, __LINE__, code);                                 \
      scoph_intrp_free(&ttt);                                                  \
      while (1) { VBlankIntrWait(); }                                          \
    }                                                                          \
  } while (0)
// #define TRY(s)                                                                 \
//   do {                                                                         \
//     ScophError code = s;                                                       \
//     if (code) {                                                                \
//                                                                                \
//       iprintf("\x1b[1;1HErr(%d): code %d\n", __LINE__, (int)code);             \
//       scoph_intrp_free(&ttt);                                                  \
//       while (1) { VBlankIntrWait(); }                                          \
//     }                                                                          \
//   } while (0);

  void draw_move(const char *content, unsigned int x, unsigned int y) {
	unsigned int row = 6 + y;
	unsigned int col = 5 + (x * 2);
	iprintf("\x1b[%u;%uH%s", row, col, content);
}

#define MAP_BG1 ((u16 *)MAP_BASE_ADR(28))
#define MAP_BG2 ((u16 *)MAP_BASE_ADR(29))
#define PAL_BANK 1

static void gfx_init(void){

  // u16 backdrop = BG_PALETTE[0];
  // dmaCopy(tilesetPal, BG_PALETTE, tilesetPalLen);
  // BG_PALETTE[0] = backdrop;
  dmaCopy(tilesetPal, &BG_PALETTE[PAL_BANK * 16],tilesetPalLen);

  dmaCopy(tilesetTiles, CHAR_BASE_ADR(1), tilesetTilesLen);

  for(int i=0;i<32 *32; i++){
    MAP_BG1[i] =0;
    MAP_BG2[i]=0;
  }

    REG_BG1CNT = BG_PRIORITY(2) | CHAR_BASE(1) | SCREEN_BASE(28) | BG_16_COLOR | BG_SIZE_0;
    REG_BG2CNT = BG_PRIORITY(1) | CHAR_BASE(1) | SCREEN_BASE(29) | BG_16_COLOR | BG_SIZE_0;
    REG_DISPCNT = MODE_0 | BG0_ON | BG1_ON | BG2_ON;
  

}

typedef enum {
  SPR_EMPTY  = 0, 
  SPR_PLAYER = 1, 
  SPR_BOX    = 2, 
  SPR_WALL   = 3, 
  SPR_GOAL   = 4, 
  SPR_LAND   = 5, 
} SpriteId;

typedef struct {
    const char *scoph_layer;
    const char *scoph_tile;
    u8          bg_layer;   
    SpriteId    sprite;
} TileRule;

typedef struct {
    const TileRule *rules;
    int             num_rules;
    int             offset_x; 
    int             offset_y;
} GameTheme;



static void render_current_board(ScophIntrp *intrp, const char *layer) {
	unsigned int board_cellw = 0, board_cellh = 0;
	TRY(scoph_board_size(intrp, &board_cellw, &board_cellh));

	for (unsigned int y = 0; y < board_cellh; ++y) {
		for (unsigned int x = 0; x < board_cellw; ++x) {
			const char *content = NULL;
			TRY(scoph_get_board_cell(intrp, layer, &content, x, y));
			draw_move(content ? content : "?", x, y);
		}
	}
}

static void draw_tile(u16 *map, int tx, int ty, SpriteId spr) {
  if (tx < 0 || tx >= 32 || ty < 0 || ty >= 32) {
    return;
  }
  map[ty * 32 + tx] = (u16)((PAL_BANK << 12) | spr);
  //map[ty * 32 + tx] = (u16)spr;
}

static const TileRule SOKOBAN_RULES[] = {
  // scoph_layer, scoph_tile, bg_layer, sprite
  { "main",       ".",        1,        SPR_EMPTY  }, 
  { "main",       "_",        1,        SPR_LAND   },
  //{ "main",       "X",        1,        SPR_EMPTY  },
  { "main",       "X",        2,        SPR_WALL   },
  { "main",       "@",        2,        SPR_BOX    },
  { "main",       "P",        2,        SPR_PLAYER },
  { "trgt",       "O",        1,        SPR_GOAL   }, 
};

static const GameTheme SOKOBAN_THEME = {
    .rules     = SOKOBAN_RULES,
    .num_rules = (int)(sizeof(SOKOBAN_RULES) / sizeof(SOKOBAN_RULES[0])),
    .offset_x  = 5,
    .offset_y  = 5, 
};

static u16 bg1_shadow[32 * 32] ALIGN(4);
static u16 bg2_shadow[32 * 32] ALIGN(4);

static void render_board_themed(ScophIntrp *intrp, const GameTheme *theme) {
    unsigned int board_cellw = 0, board_cellh = 0;
    TRY(scoph_board_size(intrp, &board_cellw, &board_cellh));

    for (unsigned int y = 0; y < board_cellh; ++y) {
        for (unsigned int x = 0; x < board_cellw; ++x) {
            int tx = theme->offset_x + (int)x;
            int ty = theme->offset_y + (int)y;

            draw_tile(bg1_shadow, tx, ty, SPR_LAND);
            draw_tile(bg2_shadow, tx, ty, SPR_EMPTY);

            const char *last_layer = NULL;
            const char *content = NULL;

            for (int r = 0; r < theme->num_rules; ++r) {
                const TileRule *rule = &theme->rules[r];

                if (!last_layer || strcmp(last_layer, rule->scoph_layer) != 0) {
                    content = NULL;
                    TRY(scoph_get_board_cell(intrp, rule->scoph_layer, &content, x, y));
                    last_layer = rule->scoph_layer;
                }

                if (content && strcmp(content, rule->scoph_tile) == 0) {
                    u16 *target_map = (rule->bg_layer == 1) ? bg1_shadow : bg2_shadow;
                    draw_tile(target_map, tx, ty, rule->sprite);
                }
            }
        }
    }
}

static bool find_player_pos(ScophIntrp *intrp, unsigned int *px, unsigned int *py) {
  unsigned int w = 0, h = 0;
  TRY(scoph_board_size(intrp, &w, &h));
  for (unsigned int y = 0; y < h; ++y) {
    for (unsigned int x = 0; x < w; ++x) {
      const char *cell = NULL;
      TRY(scoph_get_board_cell(intrp, "main", &cell, x, y));
      if (cell != NULL && (strcmp(cell, "P") == 0 ||strcmp(cell, "p") == 0)) {
        *px = x;
        *py = y;
        return true;
      }
    }
  }
  return false;
}

// static void print_choices_row(unsigned int row, const char *tag) {
//   unsigned int count = scoph_choices_count(player_choices);
//   iprintf("\x1b[%u;1H\x1b[K%s(%u):", row, tag, count);
//   for (unsigned int r = 0; r < count; ++r) {
//     unsigned int matches = scoph_choices_match_count(player_choices.choices, r);
//     for (unsigned int m = 0; m < matches; ++m) {
//       unsigned int mx = 99, my = 99;
//       scoph_choices_coords(player_choices.choices, r, m, &mx, &my);
//       iprintf("%u:%u,%u ", r, mx, my);
//     }
//   }
// }

static bool cell_is(ScophIntrp *intrp, int x, int y, const char *val) {
  unsigned int w = 0, h = 0;
  TRY(scoph_board_size(intrp, &w, &h));
  if (x < 0 || y < 0 || x >= (int)w || y >= (int)h)
  { 
	return false;
  }
  const char *c = NULL;
  TRY(scoph_get_board_cell(intrp, "main", &c, (unsigned int)x, (unsigned int)y));
  return c != NULL && strcmp(c, val) == 0;
}

static bool can_move_rd(ScophIntrp *intrp, int px, int py, int dx, int dy) {
  if (cell_is(intrp, px + dx, py + dy, "_")) {
    return true;
  }
  if (cell_is(intrp, px + dx, py + dy, "@") && cell_is(intrp, px + 2 * dx, py + 2 * dy, "_")) {
    return true;
  }
  return false;
}

static int rd_rank(ScophIntrp *intrp, int px, int py, int dx, int dy) {
  int dir_bit = (dy == 1) ? 1 : 0; // 0 = Right, 1 = Down
  if (cell_is(intrp, px + dx, py + dy, "_"))
    { 
	return 0 + dir_bit;
	}
  if (cell_is(intrp, px + dx, py + dy, "b")) {
    if (cell_is(intrp, px + 2 * dx, py + 2 * dy, "_")) 
	{
		return 2 + dir_bit;
	}
    if (cell_is(intrp, px + 2 * dx, py + 2 * dy, "f")) 
	{
		return 4 + dir_bit;
	}
  }
  return -1;
}

// static void debug_goals(ScophIntrp *intrp, unsigned int px, unsigned int py) {
//   unsigned int w = 0, h = 0, goals_left = 0, boxes_on_goal = 0;
//   TRY(scoph_board_size(intrp, &w, &h));

//   for (unsigned int y = 0; y < h; ++y) {
//     for (unsigned int x = 0; x < w; ++x) {
//       const char *m = NULL, *t = NULL;
//       TRY(scoph_get_board_cell(intrp, "main", &m, x, y));
//       TRY(scoph_get_board_cell(intrp, "trgt", &t, x, y));
//       if (t && strcmp(t, "O") == 0) {
//         goals_left++;
//         if (m && strcmp(m, "@") == 0) {
//           boxes_on_goal++;
//         }
//       }
//     }
//   }

//   const char *pm = NULL, *pt = NULL;
//   TRY(scoph_get_board_cell(intrp, "main", &pm, px, py));
//   TRY(scoph_get_board_cell(intrp, "trgt", &pt, px, py));

//   iprintf("\x1b[4;1H\x1b[K4)P:%s/%s O:%u OK:%u/6",
//           pm ? pm : "?", pt ? pt : "?", goals_left, boxes_on_goal);
// }





//---------------------------------------------------------------------------------
// Program entry point
//---------------------------------------------------------------------------------
int main(void) {
//---------------------------------------------------------------------------------


	// the vblank interrupt must be enabled for VBlankIntrWait() to work
	// since the default dispatcher handles the bios flags no vblank handler
	// is required
	irqInit();
	irqEnable(IRQ_VBLANK);

	consoleDemoInit();
  gfx_init();
	iprintf("\x1b[19;26H#%d", BUILD_NUM);

    TRY(scoph_intrp_load_json(&ttt, (const char *)game_bin));

    const char *name;
	const char *desc;
	TRY(scoph_intrp_startup(ttt, &name, &desc));

	// ansi escape sequence to set print co-ordinates
	// /x1b[line;columnH
	//iprintf("\x1b[10;10HTest game!\n");
    bool finished = false;

    // ScophIntrpResult res;
	// do {
	// 	TRY(scoph_intrp_step(ttt, &res));
	// } while (res != Finished);

    unsigned int step_count = 0;
    bool game_over = false;
ScophIntrpResult res = 0;
unsigned int i=0;

//iprintf("\x1b[1;1HStarting...\n");

// do {
// 	TRY(scoph_intrp_step(ttt, &res));
// 	step_count++;

// 	iprintf("\x1b[2;1HStep:%u Res:%d   \n", step_count, (int)res);
// 	render_current_board(ttt, "main");
// } while (res != Finished);

//iprintf("\x1b[3;1HFinished in %u steps\n", step_count);
setRepeat(15, 6);
bool needs_redraw = true;
	while (1) {
		//VBlankIntrWait();
		scanKeys();
    u16 move_keys = keysDownRepeat();
    	u16 down = keysDown();
//         if(!finished){
//         ScophIntrpResult res;
//         TRY(scoph_intrp_step(ttt, &res))

//         if (res == WaitingForChoice ) {
//       TRY(scoph_intrp_check_choices(ttt, &player_choices));
//       //on_player_choice();
//     } else if (res == Finished) {
//       finished = true;
//     }
// }

//iprintf("\x1b[1;1Hhelper1:%d", i++);


if(!game_over) {
	if(res !=WaitingForChoice && res != Finished){

	TRY(scoph_intrp_step(ttt, &res));
	step_count++;

	//iprintf("\x1b[2;1HStep:%u Res:%d   \n", step_count, (int)res);
	//render_current_board(ttt, "main");
  //render_board_themed(ttt, &SOKOBAN_THEME);
if (res == WaitingForChoice) {
  TRY(scoph_intrp_check_choices(ttt, &player_choices));
  //print_choices_row(1, "1)ALL"); 
}
      }
	  
// 	if(res == WaitingForChoice){
// 		TRY(scoph_intrp_check_choices(ttt,&player_choices))
// 	}
// } 
else if( res == WaitingForChoice){
	int dx = 0; 
	int dy = 0;
	bool pressed = false;
	const char *btn = "?";
	//const char *choice = NULL;
	if(move_keys & KEY_UP){
		dy=-1;
		pressed=true;
		btn = "U";
	}
	else if(move_keys & KEY_DOWN){
		dy=1;
		pressed=true;
		btn = "D";
	}
	else if(move_keys & KEY_LEFT){
		dx=-1;
		pressed=true;
		btn = "L";
	}
	else if(move_keys & KEY_RIGHT){
		dx=1;
		pressed=true;
		btn = "R";
	}

	unsigned int px = 0;
	unsigned int py = 0;
	if(pressed && find_player_pos(ttt, &px, &py))
	{

		// unsigned int tx = (unsigned int)((int)px + dx);
  		// unsigned int ty = (unsigned int)((int)py + dy);
		// int count = scoph_choices_count(player_choices);
		// bool submitted = false;
		// //iprintf("\x1b[2;1HP:(%u,%u) T:(%u,%u)   ", px, py, tx, ty); 

		// for(unsigned int rewrite_index =0;rewrite_index<count && !submitted;++rewrite_index){
		// 	int matches = scoph_choices_match_count(player_choices.choices,rewrite_index);
		// 	for(unsigned int match_index =0;match_index<matches;++match_index){
		// 		unsigned int mx =0;
		// 		unsigned int my=0;
		// 		scoph_choices_coords(player_choices.choices,rewrite_index,match_index,&mx,&my);

		// 		//iprintf("\x1b[3;1Htry r%u m%u M:(%u,%u)  ", rewrite_index, match_index, mx, my); 
		// 		bool dir_ok = ((dx < 0 || dy < 0) && mx == tx && my == ty) ||
        //       ((dx > 0 || dy > 0) && mx == px && my == py);
		// 		if(dir_ok){
		// 			TRY(scoph_intrp_player_choose(ttt,rewrite_index,match_index));
		// 			submitted=true;
		// 			break;
		// 		}
		// 	}

		unsigned int target_x = px;
    unsigned int target_y = py;
    int target_occ = 0; // 0 = 1st match at (target_x, target_y), 1 = 2nd match
    bool valid_move = true;

    if (dx < 0 || dy < 0) {
      // Left or Up: 1 tile away for walk, 2 tiles away for push
      int dist = cell_is(ttt, (int)px + dx, (int)py + dy, "@") ? 2 : 1;
      target_x = (unsigned int)((int)px + dist * dx);
      target_y = (unsigned int)((int)py + dist * dy);
    } else {
      // Right or Down: both anchor at (px, py); use board rank to pick 1st vs 2nd
      // int rank_r = rd_rank(ttt, (int)px, (int)py, 1, 0);
      // int rank_d = rd_rank(ttt, (int)px, (int)py, 0, 1);
      // if (dx == 1) {
      //   if (rank_r < 0) valid_move = false;
      //   else target_occ = (rank_d >= 0 && rank_d < rank_r) ? 1 : 0;
      // } else {
      //   if (rank_d < 0) valid_move = false;
      //   else target_occ = (rank_r >= 0 && rank_r < rank_d) ? 1 : 0;
      // }
  bool can_r = can_move_rd(ttt, (int)px, (int)py, 1, 0);
  bool can_d = can_move_rd(ttt, (int)px, (int)py, 0, 1);
  if (dx == 1) {
    if (!can_r) valid_move = false;
    else target_occ = 0;
  } else {
    if (!can_d) valid_move = false;
    else target_occ = can_r ? 1 : 0;
  }
    }

    unsigned int count = scoph_choices_count(player_choices);
    bool submitted = false;
    int seen = 0;

    for (unsigned int rewrite_index = 0; valid_move && rewrite_index < count && !submitted; ++rewrite_index) {
      unsigned int matches = scoph_choices_match_count(player_choices.choices, rewrite_index);
      for (unsigned int match_index = 0; match_index < matches; ++match_index) {
        unsigned int mx = 0, my = 0;
        scoph_choices_coords(player_choices.choices, rewrite_index, match_index, &mx, &my);

        if (mx == target_x && my == target_y) {
          if (seen == target_occ) {
            TRY(scoph_intrp_player_choose(ttt, rewrite_index, match_index));
            submitted = true;
            break;
          }
          seen++;
        }
      }
    }
		//}

		if (submitted) {
    TRY(scoph_intrp_step(ttt, &res));
    step_count++;
    //render_current_board(ttt, "main");
      //render_board_themed(ttt, &SOKOBAN_THEME);

    unsigned int nx = 99, ny = 99;
    find_player_pos(ttt, &nx, &ny);
    //iprintf("\x1b[2;1H\x1b[K2)B:%s (%u,%u)->(%u,%u)", btn, px, py, nx, ny);
    if (res == WaitingForChoice) {
      TRY(scoph_intrp_check_choices(ttt, &player_choices));
      //print_choices_row(3, "3)NEW");
    }

    
    needs_redraw = true;
  }


}

  if (needs_redraw) {
      render_board_themed(ttt, &SOKOBAN_THEME);
      VBlankIntrWait();
      dmaCopy(bg1_shadow, MAP_BASE_ADR((REG_BG1CNT >> 8) & 0x1F), sizeof(bg1_shadow));
      dmaCopy(bg2_shadow, MAP_BASE_ADR((REG_BG2CNT >> 8) & 0x1F), sizeof(bg2_shadow));
      needs_redraw = false;
    } else {
      VBlankIntrWait();
    }
	}

}

if (res == Finished && !game_over) {
  game_over = true;
  ScophOutcome out;
  ScophError oerr = scoph_get_outcome(ttt, &out);
  if (oerr == Ok) {
    iprintf("\x1b[18;1HGame Over");
    //iprintf("\x1b[18;1HOUTCOME: type=%d pid=%s\n", (int)out.outcome, out.player_id ? out.player_id : "null");
  } else {
    iprintf("\x1b[18;1HNO OUTCOME: err=%d\n", (int)oerr);
  }
}
//iprintf("\x1b[3;1HFinished in %u steps\n", step_count);
//game_over=true;
//iprintf("\x1b[4;1HGame Over\n");

    //unsigned int board_cellw, board_cellh;
    // TRY(scoph_board_size(ttt, &board_cellw, &board_cellh))

    // for (int y = 0; y < board_cellh; ++y) {
    //   for (int x = 0; x < board_cellw; ++x) {
    //     const char *content;
    //     TRY(scoph_get_board_cell(ttt, "main", &content, x, y))
    //     draw_move(content, x, y);
    //   }
    // }

    	//iprintf("\x1b[10;10HTest game2!\n");


	}

    }

//}


