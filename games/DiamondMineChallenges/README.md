# Diamond Mine: Challenges

![The title screen: a small mine at work](../../screenshots/title_loop_x4.gif)

A small factory puzzle: build the cheapest mine, or the fastest, for the [CHGame](https://github.com/bateske/CHGame) handheld.

**[Play it in your browser](https://devchew.github.io/diamond-mine/?game=challenges)** or **[download a release](https://github.com/devchew/diamond-mine/releases?q=challenges)**

## The game

Pick a challenge: deliver 100 coal, or 20 iron bars, or 50 diamonds from the far end of the plot. Then:

1. **Design.** Everything is switched off. Put drills on ore and lay belts to the loading bay. There is no limit on
   machines, but each one adds to the cost.
2. **Run.** START switches the mine on, and nothing can be changed any more. The clock runs until the goal is delivered.
3. **See the result.** What the machines cost, how long it took, and the stars: one for getting there, one for a low
   cost, one for a short time.

The cheapest mine and the fastest one are seldom the same, so the best cost and the best time are separate records, and
you can earn their stars with two different mines.

## The challenges

| | Deliver | Plot |
|---|---|---|
| First shift | 25 coal | 8x4 |
| Coal rush | 100 coal | 8x6 |
| Rocky road | 60 coal | 8x8 |
| Iron works | 20 iron bars | 8x6 |
| Copper wire | 30 copper bars | 8x8 |
| Long haul | 50 copper ore | 8x14 |
| Steel town | 100 iron bars | 8x10 |
| Silver spoon | 15 silver bars | 8x8 |
| Silver rush | 50 silver bars | 8x12 |
| Diamond mine | 50 diamonds | 8x16 |

## The machines

| | Cost | |
|---|---|---|
| Conveyor | $3 | carries items, in the end to one of the orange ramps of the loading bay |
| Drill | $25 | mines the ore under it |
| Splitter | $20 | shares one belt out to the left and the right |
| Smelter | $60 | turns ore into bars |
| Crusher | $80 | prepares silver ore, which cannot be smelted as it is |

Nothing can be built on rocks.

## Controls

| Button | In the design | While it runs | In a list, the menu or a message |
|---|---|---|---|
| D-pad | move the cursor | look around | choose |
| B | build or remove with what is selected | hold: 4 times faster | pick |
| hold B + D-pad | lay a line of belts, or remove along the way | | |
| A | rotate the machine under the cursor | hold: 4 times faster | close / next |
| SELECT | next machine, or remove | | in the list of challenges: the mines on the SD card |
| START | run the mine | stop it and go back to the design | close |
| hold START | open the menu | open the menu (the mine waits) | |

Running faster does not change the time you get.

In the browser:

| Console | Keyboard |
|---|---|
| D-pad | Arrows / WASD |
| A / B | X or Space / Z |
| START / SELECT | Enter / Right Shift or Backspace |

F2 reset, P pause, hold Tab to fast-forward, F10 screenshot, Esc to let go of the keyboard.

On a phone or a tablet, the buttons are on the screen.

## Menu

- **Challenges** goes back to the list. Your mine stays until you start building in another challenge: only one is kept.
- **Clear plot** takes every machine down. Press B twice to confirm.
- **Alt mode** shows what the machines are doing: a green progress bar, and a red dot when the output is stuck.
- **Swap A/B** swaps the two buttons everywhere.
- **Sound** turns all sound on or off, **Music** only the tune.

The records, the settings and the mine are saved by themselves.

## Mines on an SD card

With a microSD card in the slot, every mine you finish is saved on it as well, with its cost and time. The result page
shows its number, such as `SD #14`. There is no limit but the size of the card. Without a card the game plays the same.

SELECT in the list of challenges shows the mines saved for the one you are on, the newest first. LEFT and RIGHT turn
the page. Pick one to look at it, and then:

- START runs it again. That sets no records.
- B, pressed twice, takes it over: you can change it, and it replaces the mine you were working on.
- A goes back to the list, and your own mine is still there.

The card must be FAT16 or FAT32. Cards of 64 GB and more usually come as exFAT: format them as FAT32 on a computer. The
mines are text files in the folder `DMINE`, so you can copy them, share them and delete them there. The game itself
never changes or deletes a file.

The other game with the same machines: [the story](../DiamondMine/README.md). Back to [both](../../README.md).
