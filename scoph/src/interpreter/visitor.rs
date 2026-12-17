use crate::{common::NodeIndex, interpreter::Outcome};
use core::ffi::CStr;

use crate::{
    common::{PlayerId, TRRBTPattern},
    interpreter::{
        stack::{Frame, PlayerChoices},
        transforms::Transform,
    },
};

// tells the interpreter what the visitor is allowed to do
pub trait Capabilities {
    fn can_view_board() -> bool {
        false
    }
    fn can_stack_trace() -> bool {
        false
    }
    fn can_accept_outcome() -> bool {
        false
    }
}

/// Represents that the interpreter doesn't need to do anything with the visitor.
#[allow(dead_code)]
#[derive(Default)]
pub struct Bare;
impl Capabilities for Bare {}

/// For visitors that only want to view the board and nothing else.
#[allow(dead_code)]
#[derive(Default)]
pub struct ViewBoardOnly;
impl Capabilities for ViewBoardOnly {
    fn can_view_board() -> bool {
        true
    }
}

#[derive(Default)]
#[allow(dead_code)]
pub struct StackTraceOnly;
impl Capabilities for StackTraceOnly {
    fn can_stack_trace() -> bool {
        true
    }
}

/// Does everything that a visitor can do during the lifecycle of the interpreter. This is the
/// default choice for when an interpreter steps or runs.
#[allow(dead_code)]
#[derive(Default)]
pub struct Full;
impl Capabilities for Full {
    fn can_view_board() -> bool {
        true
    }

    fn can_stack_trace() -> bool {
        true
    }

    fn can_accept_outcome() -> bool {
        true
    }
}

#[allow(dead_code)]
#[derive(Default)]
pub struct ViewAndAccept;
impl Capabilities for ViewAndAccept {
    fn can_view_board() -> bool {
        true
    }

    fn can_accept_outcome() -> bool {
        true
    }
}


pub type StackFrameInfo = (NodeIndex, u32);

/// Allows users to view into an interpreter's current state as it runs
pub trait Visitor {
    /// Provides the name and description of the tree to be displayed however deemed fit.
    fn startup(&mut self, tree_name: &CStr, tree_description: &CStr) {
        #[cfg(feature = "std")]
        {
            println!("= Name: ===============");
            println!("{tree_name:?}");
            println!("= Description: =========");
            println!("{tree_description:?}");
        }
    }

    /// Provides a look into the current state of the tile map.
    fn view_board(&mut self, board: &TRRBTPattern) {
        #[cfg(feature = "std")]
        {
            for (layer_name, layer_rows) in board.layers() {
                println!("= {layer_name} ===========");
                for row in layer_rows {
                    for cell in row {
                        print!("{} ", cell);
                    }
                    println!();
                }
            }
        }
    }

    /// Prints out the current call stack. By default prints to stdout.
    fn stack_trace(
        &mut self,
        call_stack: &[Frame],
        transform_stack: &[Transform],
        passed_frames: &[Frame],
    ) {
        #[cfg(feature = "std")]
        {
            println!("- - - =====ES===== - - -");
            for frame in call_stack {
                print!("| ");
                print!(
                    "action: {:?}, child: {:?}, state: {:?}",
                    frame.action(),
                    frame.child(),
                    frame.state()
                );
                println!(" |");
            }
            println!("==========\n");

            if !transform_stack.is_empty() {
                println!("TS: {:?}", transform_stack);
            }

            if !passed_frames.is_empty() {
                println!("<----PS---->");
                for frame in passed_frames {
                    print!("| ");
                    print!(
                        "action: {:?}, child: {:?}, state {:?}",
                        frame.action(),
                        frame.child(),
                        frame.state()
                    );
                    println!(" |");
                }
            }
            println!();
        }
    }

    /// Presents the available rewrite choices to the player when the interpreter pushes a player
    /// node
    fn present_choices(&mut self, player_id: &PlayerId, choices: &PlayerChoices) {
        #[cfg(feature = "std")]
        {
            println!("PID:({:?}) {:?}", player_id, choices);
        }
    }

    fn accept_outcome(&mut self, outcome: Option<&Outcome>) {
        #[cfg(feature = "std")]
        {
            if let Some(outcome) = outcome {
                println!("Game had outcome: {:?}", outcome);
            } else {
                println!("Game ended in a stalemate");
            }
        }
    }
}

/// Default visitor that prints to stdout
#[allow(dead_code)]
pub struct Printer;
impl Visitor for Printer {}

// Dummy visitor that doesn't do anything
#[allow(dead_code)]
pub struct Dummy;
impl Visitor for Dummy {
    fn startup(&mut self, _tree_name: &CStr, _tree_description: &CStr) {}

    fn view_board(&mut self, _board: &TRRBTPattern) {}

    fn stack_trace(
        &mut self,
        _call_stack: &[Frame],
        _transform_stack: &[Transform],
        _passed_frames: &[Frame],
    ) {
    }

    fn present_choices(&mut self, _player_id: &PlayerId, _choices: &PlayerChoices) {}
}
