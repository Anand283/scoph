# Scoph 🐠

Scoph is an embeddable interpreter for Tile Rewrite Rule Behavior Trees (TRRBT).
Scoph can function as a C library/Rust crate, meaning game developers can create bindings for their platform/engine of choice.

## What is TRRBT?

TRRBT is a programming language that expresses tile-based games in simple behavior trees. With the current iteration of TRRBT, users have been able
to implement classic board games to full roguelikes.

Check out the [original paper](https://osf.io/btqcj/files/j6y7p).

Examples:
- [Tic-Tac-Toe](https://crowdgames.github.io/trrbt/edengine.html#tic-tac-toe)
- [Checkers](https://crowdgames.github.io/trrbt/edengine.html#checkers)
- [Connect-Four](https://crowdgames.github.io/trrbt/edengine.html#connect_four-text)
- [Sokoban](https://crowdgames.github.io/trrbt/edengine.html#sokoban~level1)
- [Minesweeper](https://crowdgames.github.io/trrbt/edengine.html#sweeper)
- [Trogue](https://crowdgames.github.io/trrbt/edengine.html#trogue)
- Etc.

### Why should I use it?

With TRRBT, game developers only have to write a program once to create a tiled game. Then with software that runs TRRBT, that game can run on a variety of 
developer platforms without having to be reimplemented with platform-specific code.

As a tool, it offers rapid experimentation to quickly create tiled games with proof-of-concepts and prototypes.

Scoph is the compatability layer that can run TRRBT programs. By embedding Scoph into a developer's platform of choice, 
you only have to write a TRRBT program once and it can function wherever you have embedded Scoph.

In short, a familiar phrase comes to mind:
> Write once, run anywhere

## How can I use Scoph?

Scoph is built with the [Rust](https://rust-lang.org) programming language, and can be used as such like a Rust crate.
However, there is also another subcrate in this project called `scoph-ffi/`, which exposes Scoph's API to the much more
bindable C programming language.

If you have a binding for your platform of choice, you can run TRRBT programs. Bindings can be created as well if they do not exist yet.
