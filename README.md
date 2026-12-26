# MAGIC POOM BALL

<p align="center">
  <img src="pictures/on-a-poom.gif" alt="MAGIC POOM BALL on a real POOM. The 8 turns into an eye, the ball tumbles, and the answer floats up: the spirits say yes">
</p>

<p align="center">
  <a href="https://jaychugstein.github.io/POOM-Apps/#MagicPoom"><img src="https://jaychugstein.github.io/POOM-Apps/images/install.png" alt="Install on your POOM" width="200"></a>
</p>

**Ask it something. Shake it. Something in the dark floats up and tells you. It has never once been unsure of itself, and it would like you to stop asking how it knows.**

MAGIC POOM BALL is a fortune-telling ball for the [POOM](https://github.com/The-POOM/the_poom) handheld. A twenty-sided die floats in black liquid behind a round window. It tumbles when you shake it, rises out of the murk, taps the glass, and settles flat with your answer.

<p align="center">
  <img src="pictures/asking.gif" alt="Shaking the POOM, and an answer floating up">
</p>

**Version 0.7** · [Meet it](#meet-it) · [How to ask](#how-to-ask) · [How it works](#how-it-works) · [Put it on your POOM](#put-it-on-your-poom)

## Meet it

**Name:** MAGIC POOM BALL. It had another one. It won't say.

**Age:** It was already old when the ball was made.

**Job:** Knowing.

**Lives in:** The dark part, behind the 8. Sometimes the 8 blinks. That isn't an 8.

**Likes:** Yes or no questions. Being held. The quiet just after you ask.

**Dislikes:** "Are you sure?" Daylight. Being set face down, although it does think of something new to say while it's down there.

**Says:** One of 44 things. Nine times out of ten it's a plain yes or no. The rest of the time, they're sleeping.

**Friends:** "They." Please don't ask who.

<p align="center">
  <img src="pictures/title.gif" alt="The title screen. Watch the 8">
</p>

## How to ask

1. Open it on the POOM: **THE GAMER**, then **GAME SLOT**, then **PLAY CURRENT GAME**.
2. **Lay it flat** on a table when it asks. The bubble settles, the ring fills, and it says **GOT IT**. That teaches it which way is level.
3. Pick it up and **shake it**. The ball rolls over and shows you its window.
4. **Ask a yes or no question out loud**, and shake again.
5. Hold it so you can read it, and wait. It takes about a second. It already knew.

The lights glow **green** for yes, **red** for no and **orange** when it won't say. Each one has its own sound, too: yes climbs, no sinks, and the others can't settle.

### Ways to shake it

It matters how you shake it. The die goes the way you send it.

| Shake | What the die does |
| --- | --- |
| Side to side | Rolls sideways |
| Up and down | Tumbles end over end |
| Toward you and away | Sinks and lunges at the glass |
| Twist it back and forth | Gets caught in a whirlpool |
| Hard | Everything at once, faster, with a storm of bubbles |
| A gentle rock | Nothing. It knows you didn't mean it |

How you shake it doesn't change your odds. It would like you to believe that.

### Things to try

- **Tilt it slowly** while an answer is showing. The die floats, so it drifts to whichever side is highest, dragging on the glass as it goes.
- **Stand it up straight.** The die comes away from the glass and dims.
- **Tip it forward.** It sinks. Tip it back and the same answer rises again.
- **Turn it face down**, then back up. New answer, just like the toy on your shelf.
- **Spin it flat on the table.** The liquid takes a moment to catch up.
- **Leave it alone.** After a while it goes back down, then comes up to ask for another question.
- **Watch the title screen.** Keep watching.

<p align="center">
  <img src="pictures/tilting.gif" alt="Tilting the POOM, and the die drifting in the liquid">
</p>

### Buttons

You don't need any, but these are there:

| Button | What it does |
| --- | --- |
| A | Skips the flat step. After that, gives you an answer without shaking |
| Up or down | Sound on or off |
| B, twice | Leave, if it lets you |

## Everything it can say

<p align="center">
  <img src="pictures/answers.png" alt="All 44 answers">
</p>

There are 20 ways to say yes, 20 ways to say no, and 4 ways to not say. For each question, the die is given ten yes faces, eight no faces and two that won't tell you. It never gives you the same answer twice in a row.

## How it works

There are no canned animations. Everything you see is worked out up to 50 times a second from how the POOM is really moving.

### 1. Feeling your hand

The motion chip (an LSM6DS3TR-C) measures pushing and turning in three directions each, **208 times a second**. The app takes its newest reading twice for every picture it draws. From those it knows which way is down, how hard you're shaking and how fast you're turning.

### 2. Learning which way is up

While it's lying flat, it averages about a second of readings. That tells it what level looks like on your POOM, and what "not turning" looks like, because no two chips agree exactly. When you pick it up, it works out which edge is the top from how you hold it, and remembers.

### 3. The die

It's a real twenty-sided solid, with a position, a spin, and weight. The face you read is whichever one ends up against the window.

- **It floats**, so it always heads for whichever way is up.
- **The glass stops it.** The first corner to touch pushes back, and it rolls until a face is flat. You get your answer as soon as you can read it, and it finishes straightening up while you do.
- **The liquid is slow.** When you turn the ball, the liquid stays still at first, then gets dragged along, and the die goes with the liquid.
- **Shaking** throws it about and knocks it into the walls. The app works out how much of your shake is across, up and down, in and out, or twisting, and spins the die to match.

### 4. The dark

The POOM's screen can only do on or off, with no greys. The liquid swallows light with depth, so the edges of the die grow in from its corners as it comes up, and each side lights from the middle outwards as it turns toward you. That's what makes it rise out of the murk instead of just appearing. Once it settles, everything goes dark except your answer.

While you shake, the liquid clears a little, so you can see the faces and words going past.

### 5. Choosing

New answers are dealt onto the faces while the die is too deep to read. After that, nothing decides for you. The tumbling does.

### What it doesn't do

- **It doesn't listen.** The POOM has no microphone. You can whisper, and it can't hear you. It answers anyway, which is worse.
- **It doesn't use Wi-Fi or Bluetooth.** Nothing leaves the POOM.
- **It doesn't remember your questions.** It only saves your sound setting and how your POOM is held.
- **It can't tell the future.** It picks by tumbling. Don't let it make your real decisions, however sure it sounds.

**The lights flicker while you shake it.** If flickering lights are a problem for you, or for anyone nearby, this one isn't for you.

## Put it on your POOM

<p align="center">
  <a href="https://jaychugstein.github.io/POOM-Apps/#MagicPoom"><img src="https://jaychugstein.github.io/POOM-Apps/images/install.png" alt="Install on your POOM" width="200"></a>
</p>

1. Open **[the install page](https://jaychugstein.github.io/POOM-Apps/#MagicPoom)** in **Chrome or Edge** on a computer.
2. Switch your POOM off and plug it in, using its right-side port. Hold **A** while you switch it on.
3. Click **Install** under MAGIC POOM BALL, and pick **USB JTAG/serial debug unit**.
4. Switch the POOM off and on. MAGIC POOM BALL starts.

To open it again later: **THE GAMER**, then **GAME SLOT**, then **PLAY CURRENT GAME**. Your POOM needs firmware 1.0.19 or newer.

**To keep it on your SD card**, click **Put it on my SD card** on the install page instead. It goes in the **JC Collection** folder. Then open **THE GAMER**, **GAME SLOT**, **LOAD NEW BIN**, then **JC Collection**, and pick it.

**Got an SD card reader?** [Download MagicPoom.bin](https://github.com/jaychugstein/POOM-Apps/raw/main/apps/MagicPoom.bin) and copy it into the card's `apps` folder, then open **THE GAMER**, **GAME SLOT**, **LOAD NEW BIN** and pick it.

<details>
<summary>Build it into the firmware yourself</summary>

You need a Mac with the [POOM firmware](https://github.com/The-POOM/the_poom) in `~/esp/the_poom`, and ESP-IDF, the way the POOM's own instructions set it up. It was built with firmware 1.0.19.

1. Download the `MagicPoom` zip, `magicpoom-build.sh` and `magicpoom-flash.sh` from [Releases](../../releases) into Downloads. Don't unzip the zip.
2. Open Terminal, paste this, and wait for **BUILD OK**:

   ```
   bash ~/Downloads/magicpoom-build.sh
   ```

3. Turn the POOM off. Plug the cable into the right-side port, then hold **A** while you turn it on.
4. Paste this, and wait for **FLASH OK**:

   ```
   bash ~/Downloads/magicpoom-flash.sh
   ```

5. Restart the POOM and open **THE GAMER**, then **MAGIC POOM BALL**.

The build keeps any other apps you've added. If space is tight, it makes room by leaving out debug messages.

</details>

## For tinkerers

| File | What's in it |
| --- | --- |
| `magic_core.c`, `magic_core.h` | The whole app, apart from the hardware. It also runs on a computer, which is how it was tested |
| `mg_text.inc` | The letters and every answer, in `ANSWERS` |
| `mg_float.inc` | The liquid, the die and the bubbles |
| `mg_draw.inc` | Drawing the die, the window and the ball |
| `mg_show.inc` | The flat step, the title, the lights and the order of things |
| `menu_magic.c` | The motion chip, screen, lights, buzzer, buttons and save |

Want to give it new things to say? Add a row to `ANSWERS`. Put `|` between lines, and a star in front of a line to make it big if it fits. Short lines fit best.

## Licence

MIT. See [LICENSE](LICENSE) and [CREDITS.md](CREDITS.md). Made by Jay Chugstein.

MAGIC POOM BALL is its own thing, and isn't connected with or endorsed by the makers of any other fortune-telling ball.

*It says thank you for reading. It says it was watching.*
