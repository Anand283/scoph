
#include <gba_console.h>
#include <gba_video.h>
#include <gba_interrupt.h>
#include <gba_systemcalls.h>
#include <gba_input.h>
#include <stdio.h>
#include <stdlib.h>

#include "scoph.h"    
#include "game_bin.h"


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
	unsigned int row = 5 + y;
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

do {
	TRY(scoph_intrp_step(ttt, &res));
	step_count++;

	//iprintf("\x1b[2;1HStep:%u Res:%d   \n", step_count, (int)res);
	render_current_board(ttt, "main");
} while (res != Finished);
//iprintf("\x1b[3;1HFinished in %u steps\n", step_count);
game_over=true;
//iprintf("\x1b[4;1HGame Over\n");
	//iprintf("\x1b[10;10HTest game1!\n");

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

}


