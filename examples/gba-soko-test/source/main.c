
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

#define BUILD_NUM 3


ScophIntrp *ttt;
ScophPlayerChoices player_choices;

#define TRY(s)                                                                 \
  do {                                                                         \
    ScophError code = s;                                                       \
    if (code) {                                                                \
                                                                               \
      iprintf("\x1b[1;1HErr(%d): code %d\n", __LINE__, (int)code);             \
      scoph_intrp_free(&ttt);                                                  \
      while (1) { VBlankIntrWait(); }                                          \
    }                                                                          \
  } while (0);

  void draw_move(const char *content, unsigned int x, unsigned int y) {
	unsigned int row = 6 + y;
	unsigned int col = 5 + (x * 2);
	iprintf("\x1b[%u;%uH%s", row, col, content);
}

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

static void print_choices_row(unsigned int row, const char *tag) {
  unsigned int count = scoph_choices_count(player_choices);
  iprintf("\x1b[%u;1H\x1b[K%s(%u):", row, tag, count);
  for (unsigned int r = 0; r < count; ++r) {
    unsigned int matches = scoph_choices_match_count(player_choices.choices, r);
    for (unsigned int m = 0; m < matches; ++m) {
      unsigned int mx = 99, my = 99;
      scoph_choices_coords(player_choices.choices, r, m, &mx, &my);
      iprintf("%u:%u,%u ", r, mx, my);
    }
  }
}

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

	while (1) {
		VBlankIntrWait();
		scanKeys();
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
	render_current_board(ttt, "main");
if (res == WaitingForChoice) {
  TRY(scoph_intrp_check_choices(ttt, &player_choices));
  print_choices_row(1, "1)ALL"); 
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
	if(down & KEY_UP){
		dy=-1;
		pressed=true;
		btn = "U";
	}
	else if(down & KEY_DOWN){
		dy=1;
		pressed=true;
		btn = "D";
	}
	else if(down & KEY_LEFT){
		dx=-1;
		pressed=true;
		btn = "L";
	}
	else if(down & KEY_RIGHT){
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
      int dist = cell_is(ttt, (int)px + dx, (int)py + dy, "b") ? 2 : 1;
      target_x = (unsigned int)((int)px + dist * dx);
      target_y = (unsigned int)((int)py + dist * dy);
    } else {
      // Right or Down: both anchor at (px, py); use board rank to pick 1st vs 2nd
      int rank_r = rd_rank(ttt, (int)px, (int)py, 1, 0);
      int rank_d = rd_rank(ttt, (int)px, (int)py, 0, 1);
      if (dx == 1) {
        if (rank_r < 0) valid_move = false;
        else target_occ = (rank_d >= 0 && rank_d < rank_r) ? 1 : 0;
      } else {
        if (rank_d < 0) valid_move = false;
        else target_occ = (rank_r >= 0 && rank_r < rank_d) ? 1 : 0;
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
    render_current_board(ttt, "main");

    // +++ ADDED (Debug #2): button pressed & where 'p' actually landed +++
    unsigned int nx = 99, ny = 99;
    find_player_pos(ttt, &nx, &ny);
    iprintf("\x1b[2;1H\x1b[K2)B:%s (%u,%u)->(%u,%u)", btn, px, py, nx, ny);

    if (res == WaitingForChoice) {
      TRY(scoph_intrp_check_choices(ttt, &player_choices));
      // +++ ADDED (Debug #3): all possible coords for the new location +++
      print_choices_row(3, "3)NEW");
    }
  }
}
	}

}

if (res == Finished) {
  ScophOutcome out;
  ScophError oerr = scoph_get_outcome(ttt, &out);
  if (oerr == Ok) {
    iprintf("OUTCOME: type=%d pid=%s\n", (int)out.outcome, out.player_id ? out.player_id : "null");
  } else {
    iprintf("NO OUTCOME: err=%d\n", (int)oerr);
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


