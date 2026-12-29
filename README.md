# SUPER HAMSTER BALL JR

<p align="center">
  <img src="pictures/title.gif" alt="A hamster in a ball rolls in and the name jumps up behind him. Then Mr. Cheeks, a giant hamster, sneaks in and tries to eat him.">
</p>

<p align="center">
  <a href="https://jaychugstein.github.io/POOM-Apps/#SuperHamsterBallJr"><img src="https://jaychugstein.github.io/POOM-Apps/images/install.png" alt="Install on your POOM" width="200"></a>
</p>

**He's a hamster. He's in a ball. You're holding the whole world, so try not to drop him.**

Tilt your [POOM](https://github.com/The-POOM/the_poom) and the ground tips with it. Roll him over hills, past cats and across Swiss cheese to the goal, in real 3D.

<p align="center">
  <img src="pictures/play.gif" alt="Rolling round corners in space, dodging sliding cats, flipping off a ski jump, crossing a floor full of holes, and taking the tight corners of The Snake">
</p>

**Version 1.1** · [What's in it](#whats-in-it) · [The goal is hungry](#the-goal-is-hungry) · [How to play](#how-to-play) · [Stunt park and bowling](#stunt-park-and-bowling) · [Put it on your POOM](#put-it-on-your-poom) · [Questions](#questions)

## What's in it

- **20 levels in four worlds:** Outer Space, Cloud Land, Cheese Moon and Cat Country. Half pipes, trampolines, moving platforms, giant spinning carrots, a mega ramp, and cats who won't get out of the way.
- **Three medals on every level:** reach the goal, grab all the stars, and find the one big hidden star.
- **Your best time and your most stars** are kept for every level.
- **A bowling alley** after every world. One roll. Ten pins.
- **A stunt park** when you've finished all 20.
- **No countdown, no lives and no points to worry about.** You will fall off, and he'll live. It only costs you time.
- **Nine lights** that run faster as he does, and follow whatever's going on.

It takes about 20 minutes to get through once, more if you fall a lot. Getting every star takes a lot longer.

## The goal is hungry

<p align="center">
  <img src="pictures/cheeks.gif" alt="Mr. Cheeks catches the ball, rolls it from cheek to cheek, swells up, and spits it at the screen. The hamster slides down the glass. Then a burp, and GOAL!">
</p>

There's no finish line. There's **Mr. Cheeks**. Roll into his mouth and he'll do what hamsters do: stuff you in his cheeks. He always spits you out again. So far.

## How to play

Hold your POOM however you like. When it says **HOLD IT STILL**, wait a second, and that becomes flat. It does it again after every fall, so you can sit up, lie down, or roll over.

| | What it does |
| --- | --- |
| **Tilt** | Tips the world, and he rolls |
| **Hold A** (the outer button) | Speed boost |
| **Hold B** (the inner button) | Brake |
| **Up** and **Down** | Look from higher up or lower down |
| **Left** and **Right** | Turn the camera |
| **Hold A + B together** | The menu |

The menu has options, the level list, and **POOM MENU** to leave the game. **LEVEL THE TILT** makes however you're holding it now the new flat.

A few tips:

- Small tips of the hand go a long way. If he's getting away from you, hold **B**.
- Wait for the cats. They shove.
- **A** is fast. It's also how most hamsters leave the road.
- Fall six times in one level and he starts being careful near the edges. He's had enough too.
- Going for a time? The clock keeps running when you fall off.
- You don't have to get every star in the same go as your best time. Each one is kept.

## Stunt park and bowling

<p align="center">
  <img src="pictures/extras.png" alt="Flying off a ramp and crushing a toy car in the stunt park, and knocking down pins in the bowling alley">
</p>

**The stunt park** has no goal, no clock, and walls all the way round so you can't fall out. This is the one place with points: you get them for flips, air and flat cars. It has ramps, curved walls, a hamster wheel that fires you out like a rocket, and ten toy cars that would look better flat. There are six dares:

- Crush 10 cars
- 1 second of air
- Double flip
- 3 cars in one go
- Every star
- 50,000 points

Your best score there is kept too.

**The bowling alley** gives you one roll. You can steer until the arrows end, then it's up to him. **The lane leans**, a different way every time. The sign in the corner says which way, and how much: two arrows for a little, three for a lot. Aim off to the other side and let him drift back to the pins.

## Put it on your POOM

<p align="center">
  <a href="https://jaychugstein.github.io/POOM-Apps/#SuperHamsterBallJr"><img src="https://jaychugstein.github.io/POOM-Apps/images/install.png" alt="Install on your POOM" width="200"></a>
</p>

1. Open **[the install page](https://jaychugstein.github.io/POOM-Apps/#SuperHamsterBallJr)** in **Chrome or Edge** on a computer.
2. Switch your POOM off and plug it in, using its right-side port. Hold **A** while you switch it on.
3. Click **Install** under SUPER HAMSTER BALL JR, and pick **USB JTAG/serial debug unit**.
4. Switch the POOM off and on. In he rolls.

To open it again later: **THE GAMER**, then **GAME SLOT**, then **PLAY CURRENT GAME**. Your POOM needs firmware 1.0.19 or newer.

**To keep it on your SD card**, click **Put it on my SD card** on the install page instead. It goes in the **JC Collection** folder. Then open **THE GAMER**, **GAME SLOT**, **LOAD NEW BIN**, then **JC Collection**, and pick it.

**Got an SD card reader?** Copy `release/SuperHamsterBallJr.bin` into the card's `apps` folder, then open **THE GAMER**, **GAME SLOT**, **LOAD NEW BIN** and pick it.

## Questions

**He rolls by himself.** Hold **A + B** for the menu, pick **LEVEL THE TILT**, and keep it still for a second.

**Which level am I on?** **PLAY** opens on the next one you haven't beaten. You can go back to any level you've reached.

**When does it save?** By itself, every time you finish a level. If you leave in the middle of one, that level starts over next time.

**It's too loud, or too bright.** **OPTIONS** has the sound, five volumes and the lights.

**I can't see where I'm going.** Hold **Up** to look down from higher. It remembers.

**How do I get back to the POOM?** Hold **A + B**, then pick **POOM MENU**. From the main menu, pick **QUIT**. On the title screen, press **B**, then **A** to say yes.

<details>
<summary>For tinkerers</summary>

You need [ESP-IDF](https://github.com/espressif/esp-idf) 6.1, the version the POOM uses.

```
idf.py set-target esp32c5
idf.py build
```

The game is `build/SuperHamsterBallJr.bin`. It runs from the POOM's game slot. To open every level while you test, see the note in `main/CMakeLists.txt`.

| File | What's in it |
| --- | --- |
| `main/levels.h` | Every level, as plain lists of numbers. Change one and roll on it |
| `main/game.c` | The rolling, the camera, the screens and the lights |
| `main/render.c` | Solid 3D for a chip with no maths unit |
| `main/cheeks.h` | Mr. Cheeks up close, and the title screen |
| `main/audio.h`, `main/synth.h` | The noises, and how a buzzer plays them |
| `main/feel.h` | Which way is down |
| `main/hw.c` | The POOM's screen, buttons, lights, motion chip and buzzer |
| `main/art.h`, `main/pics.h` | The pictures. `tools/big.py` makes `pics.h` |
| `test/run.sh` | A robot plays the whole game on a computer, and tries hard to break it |

</details>

## Licence

MIT. See [LICENSE](LICENSE), and [CREDITS.md](CREDITS.md) for the work this is built on. Made by Jay Chugstein. Not an official POOM app.

*Mind the cats.*
