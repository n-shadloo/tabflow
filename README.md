# TabFlow

A browser-tab suspension simulator in C++ with a custom scoring formula, an indexed min-heap and an interactive raylib window.

![Demo showing a blocked heap root, a priority change and a tab suspension](docs/gameplay.gif)

## About

This was my **second project for the Data Structures course** at the **University of Guilan** (Fall 2026). The project uses an expression tree to calculate tab scores and a hand-built min-heap to track priorities. Both the terminal and window versions run the same simulation.

## Features

- Set a scoring formula using `visits`, `idle`, numbers, parentheses and arithmetic operators
- Open tabs with parent–child relationships, adjust a tab's score, or advance idle time for every active tab
- Suspend the lowest-scoring eligible tab, breaking ties by the smaller tab ID
- Keep parents active while they have active children. Closing a tab makes its children root tabs
- Inspect the active and suspended tabs, the live heap and the command log in the window
- Pan and zoom the expression tree, switch between preorder, inorder and postorder, and copy a traversal

## How suspension works

Each tab's score is its formula result plus any points added by `BOOST`. The heap keeps every active tab, including parents that currently have active children. When suspending a tab, the simulator temporarily removes blocked heap roots until it finds an eligible tab. After suspending that tab, it puts the blocked entries back and checks eligibility again for the next pick. The window shows both the heap root and the next eligible tab so you can see when they differ.

| Structure | File | What it does here |
| --- | --- | --- |
| Expression tree | `expression.h/.cpp` | parses and evaluates the scoring formula and prints its traversals |
| Indexed min-heap | `heap.h/.cpp` | tracks active tabs by score and updates each tab's heap index after a swap |
| Sorted tab registry | `session.h/.cpp` | finds tabs by ID and remembers previously used IDs |
| Parent and sibling links | `heap.h`, `session.cpp` | track tab relationships and whether each parent has active children |

## Getting started

You need a C++17 compiler and `make`.

**Terminal version**

```bash
make
./tabflow
```

**Window version** needs [raylib](https://www.raylib.com/).

```bash
brew install raylib   # macOS
make tabflow-gui
./tabflow-gui
```

On Linux, install the raylib development files and make sure `pkg-config --libs raylib` succeeds.

Run `make demo` to open a ready-to-explore session. The heap starts with a blocked parent at its root and a different tab marked as the next suspension candidate.

## How to use

The terminal accepts one command per line. Start with `FORMULA`, then add some tabs. A parent ID of `0` opens a root tab.

```text
FORMULA visits * 3 - idle
OPEN 1 parent=0 visits=1 idle=20
OPEN 2 parent=1 visits=3 idle=4
SUSPEND 1
LIST
END
```

This suspends T2 at score 5 while T1 stays active at score −17. T1 becomes eligible as soon as its child is suspended.

| Command | What it does |
| --- | --- |
| `FORMULA <expression>` | sets the session's formula and prints three tree traversals |
| `OPEN <id> parent=<id> visits=<n> idle=<minutes>` | opens a tab and adds it to the heap |
| `BOOST <id> <points>` | adds signed points to an active tab's score |
| `IDLE <minutes>` | advances active tabs' idle time and recalculates their scores |
| `SUSPEND <count>` | suspends up to that many eligible tabs |
| `CLOSE <id>` | closes a tab and detaches its children |
| `LIST` | lists active and suspended tabs |
| `END` | ends the session |

In the window, click an action to open its form or type the same commands in the command bar. Press Enter to run a command and use the up and down arrows to revisit command history. Drag the expression tree to pan and scroll over it to zoom.

## Project structure

```text
src/
  expression.h/.cpp  formula parsing, evaluation and traversals
  heap.h/.cpp        indexed min-heap and tab records
  session.h/.cpp     command handling, tab relationships and scoring
  main.cpp           terminal command loop
  gui/
    app.h/.cpp       window state, input handling and demo data
    draw.h/.cpp      panels, tree, heap and command forms
    clicks.h/.mm     macOS trackpad tap handling
    main.cpp         raylib window and event loop
```

## Screenshots

| Live workspace | Boost a tab |
| --- | --- |
| ![Heap root and next eligible tab in the workspace](docs/gui-workspace.png) | ![Boost form with a signed points value](docs/gui-boost.png) |

| Suspension result | Expression traversal |
| --- | --- |
| ![Suspended tabs after applying the next suspension](docs/gui-suspended.png) | ![Postorder traversal beneath the expression tree](docs/gui-expression.png) |

## License

[MIT](LICENSE)
