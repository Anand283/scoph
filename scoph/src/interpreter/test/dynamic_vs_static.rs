// Meant to test the time differences between using static vs. dynamic transforms
// include specs with your statistics!

use core::ffi::CStr;
use core::time::Duration;
use std::time::Instant;

use crate::common::BehaviorTree;
use crate::interpreter::visitor::ViewAndAccept;
use crate::interpreter::{Interpreter, Outcome, Visitor};
use crate::prelude::TRRBTPattern;

use pretty_assertions::assert_eq;

#[derive(Debug)]
struct TimeTester {
    ticks: u16,
    start: Instant,
    end: Instant,
}

impl Default for TimeTester {
    fn default() -> Self {
        Self {
            ticks: 0,
            start: Instant::now(),
            end: Instant::now(),
        }
    }
}

impl Visitor for TimeTester {
    fn startup(&mut self, _tree_name: &CStr, _tree_description: &CStr) {
        self.start = Instant::now();
    }

    fn view_board(&mut self, _board: &TRRBTPattern) {
        self.ticks += 1;
    }

    fn accept_outcome(&mut self, _outcome: Option<&Outcome>) {
        self.end = Instant::now();
    }
}

impl TimeTester {
    fn time_taken(&self) -> Duration {
        self.end - self.start
    }
}

const DVS_PATH: &str = "../games/tests/dynamic_vs_static";

fn load_dyn_and_st(test_name: &str) -> (BehaviorTree, BehaviorTree) {
    let d =
        BehaviorTree::load_from_json_file(format!("{DVS_PATH}/{}/dyn.json", test_name).as_str())
            .unwrap();
    let s = BehaviorTree::load_from_json_file(format!("{DVS_PATH}/{}/st.json", test_name).as_str())
        .unwrap();

    (d, s)
}

fn test_times(
    test_name: &str,
    expectation: impl Fn(&Interpreter),
) -> ((Duration, u16), (Duration, u16)) {
    println!("================ {test_name} ===============");
    let (d, s) = load_dyn_and_st(test_name);

    let mut dtt = TimeTester::default();
    let mut di = Interpreter::new(d);
    di.run::<_, ViewAndAccept>(&mut dtt).unwrap();
    expectation(&di);

    let mut stt = TimeTester::default();
    let mut si = Interpreter::new(s);
    si.run::<_, ViewAndAccept>(&mut stt).unwrap();
    expectation(&di);

    ((dtt.time_taken(), dtt.ticks), (stt.time_taken(), stt.ticks))
}

fn x_won(i: &Interpreter) {
    assert_eq!(i.outcome(), Some(&Outcome::Win("X".into())))
}

#[test]
fn rw_slant() {
    let ((dyn_time, dyn_ticks), (st_time, st_ticks)) = test_times("rw_slant", x_won);

    println!("DYNAMIC TIME: {dyn_ticks} ticks, {:?}", dyn_time);
    println!("STATIC TIME: {st_ticks} ticks, {:?}", st_time);
}

#[test]
fn rw_r90() {
    let ((dyn_time, dyn_ticks), (st_time, st_ticks)) = test_times("rw_r90", x_won);

    println!("DYNAMIC TIME: {dyn_ticks} ticks, {:?}", dyn_time);
    println!("STATIC TIME: {st_ticks} ticks, {:?}", st_time);
}

#[test]
fn match_r90_slant() {
    let ((dyn_time, dyn_ticks), (st_time, st_ticks)) = test_times("match_r90_slant", x_won);

    println!("DYNAMIC TIME: {dyn_ticks} ticks, {:?}", dyn_time);
    println!("STATIC TIME: {st_ticks} ticks, {:?}", st_time);
}

#[test]
fn all_dvs() {

}

