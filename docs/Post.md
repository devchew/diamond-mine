![Diamond Mine - Title screen|500x500](upload://w6uWTuNojSw6hW5RXovdZ2ThsQy.gif)

**[Play it in your browser](https://devchew.github.io/diamond-mine/)** or get the build, screenshots and source code on [GitHub](https://github.com/devchew/diamond-mine). The game is waiting for review, and once it's approved I'll add it directly to this post.

Diamond Mine is a factory-building game, something like Factorio Lite :slight_smile:

You are an engineer and you have just bought a plot of land: narrow, but very, very long. You can only afford its first few metres, and the diamonds lie at its far end.

Put drills on ore, lay belts to the loading bay, and it sells everything it gets. Spend the money on more machines, faster belts and the next rows of land, and dig your way down to the diamonds. Selling the first one wins the game.

## How to play

* **Drills** mine the ore under them: coal, iron, copper, silver and diamonds.
* **Belts** carry it to one of the orange ramps of the loading bay, at the top of the plot.
* **Smelters** turn ore into bars, which are worth much more.
* **Crushers** prepare silver ore, which cannot be smelted as it is.
* **Splitters** share one belt out to the left and the right.
* **Contracts** pay a bonus for a delivery, and finishing them unlocks more in the shop.
* **Dynamite** clears the rocks that block your land. The shop sells it late in the game.


## Controls

| Button | In the game | In the shop, the menu or a message |
|----|----|----|
| D-pad | move the cursor | choose |
| B | build, remove or blast with what is selected | buy / pick |
| hold B + D-pad | lay a line of belts, or remove along the way |  |
| A | rotate the machine under the cursor | close / next |
| SELECT | next machine or tool |  |
| START | open the shop, once you have earned some money | close |
| hold START | open the menu |  |

## A little about development

At a time when AI is everywhere, I tried to make a game in the spirit of "AI-assisted", not "AI-made". I primarily work in VS Code/WebStorm, so I needed some way to build and test the game in that environment.

The first thing was building. I didn't want to spend a lot of time figuring out how to set up PlatformIO, since I would probably need a custom setup for it, so I decided to use arduino-cli and wrap it in [a simple script](https://github.com/devchew/diamond-mine/blob/master/scripts/build.sh) run as a VS Code task. Of course, I let Claude set that up. Let the AI do the work that is not interesting :slight_smile:

With the build pipeline in place, it was time for an emulator. There is already a great one, so there was no need to make another. I just packed it as a VS Code plugin, and that was enough: [CHGame Emulator](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-emulator).

After that, work on the game went smoothly. I used a simple VS Code plugin to edit sprites directly, and a script to convert them to header files. That was OK for the first prototypes and the very simple proof-of-concept graphics.

For coding, I only used inline code completion from the free Copilot, or asked Claude how to do things. I wanted to know how the mechanics work, and the more changes I make with AI, the less I know about the project.

This setup worked fine until the game loop was almost finished and it was time to make some serious graphics. Editing in one tool, converting the images to code and then building just to see the result was tedious, and the editor was not so great. So I decided it was time for yet another plugin. I described to Claude the flow I wanted and the similar tools that work for me, and after some iterations the [sprite and scene editor plugin](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-designer) was born.

With all the tooling I needed, the game was mostly finished: the main storyline and all the machines were done. Then came the moment when I handed the project over to Claude, to optimize the game further and add music. I had less and less time, and I still needed working music and a way around the entity limit. Claude did it flawlessly.

The music runs on a [rewrite of ATM-lib](https://github.com/devchew/diamond-mine/tree/master/lib/MineCore/src/mine/audio), and AI made the background track and the sound effects.

While AI made all the music, the final sprites were made mostly by me. Some of them were adapted from [an asset pack](https://mwaayk.itch.io/16x16-automation-asset-pack) I bought a while ago.

## Hardware

Since I don't have any real hardware to test the game on, I made something in between. It's not a proper CHGame console: I simply put a Raspberry Pi Zero 2 W, some buttons, a screen and a battery into a GBA case, and it was enough for testing.

![rpiconsole|690x440](upload://kIdLbHnX67bcVdlHTTJt3zCFGbj.jpeg)

