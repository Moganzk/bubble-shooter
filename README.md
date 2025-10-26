# Bubble Shooter (SFML 3.0.0)

A modern, animated Bubble Shooter game written in C++ using SFML 3.0.0. Features smooth graphics, sound effects, levels, scoring, and a polished UI. Built for Code::Blocks and the GNU GCC compiler on Windows.

---

## 🎮 Game Features
- Classic Bubble Shooter gameplay
- Animated bubbles and popping effects
- Multiple levels with increasing difficulty
- Score and level display
- Modern, dark-themed UI with sky blue highlights
- Sound effects for shooting, popping, and level up
- Start, pause, game over, and level transition screens

---

## 🕹️ Controls
- **Left/Right Arrow**: Aim shooter
- **Spacebar**: Shoot bubble
- **P**: Pause/Resume
- **R**: Restart (on Game Over)
- **ESC**: Quit (on Game Over)

---

## 🖥️ Requirements
- **SFML 3.0.0** (DLLs and static libs)
- **Code::Blocks** IDE (or any C++17-compatible environment)
- **GNU GCC Compiler**
- **Windows** (tested)
- **Audio files**: `pop.wav`, `shoot.wav`, `levelup.wav` (must be real WAV files, not renamed MP3s)
- **Font**: `arial.ttf` (included)

---

## 🛠️ Build & Run Instructions

### 1. **Install SFML 3.0.0**
- Download and extract SFML 3.0.0 from [https://www.sfml-dev.org/](https://www.sfml-dev.org/)
- Place the `include` and `lib` folders somewhere accessible
- Copy the required DLLs (`sfml-graphics-3.dll`, `sfml-window-3.dll`, `sfml-system-3.dll`, `sfml-audio-3.dll`) to your project folder or system PATH

### 2. **Project Setup (Code::Blocks)**
- Open `bubble shooter.cbp` in Code::Blocks
- Go to **Project > Build options**
    - **Compiler settings > Other options**: Add
      ```
      -fexceptions
      -std=c++17
      ```
    - **Search directories > Compiler**: Add the path to SFML's `include` folder
    - **Search directories > Linker**: Add the path to SFML's `lib` folder
    - **Linker settings**: Add (in this order):
      ```
      sfml-graphics
      sfml-window
      sfml-system
      sfml-audio
      ```
      (Or use the static/dynamic versions as needed)
- Ensure all DLLs and resource files (`.wav`, `.ttf`) are in the executable directory

### 3. **Build & Run**
- Clean and build the project
- Run the executable (`bin/Debug/bubble shooter.exe`)

---

## 🧩 Troubleshooting
- **Sound not playing?**
  - Ensure your `.wav` files are real WAVs, not renamed MP3s. Convert using Audacity or an online tool.
  - Make sure the DLLs for SFML audio are present.
- **Font not loading?**
  - Ensure `arial.ttf` is in the project directory.
- **SFML errors or missing DLLs?**
  - Make sure all required SFML DLLs are in the same folder as your executable or in your system PATH.
- **Build errors about event handling?**
  - This project uses the new SFML 3.0.0 event API (`event->kind`, `sf::Event::Kind::KeyPressed`).
  - Make sure your SFML headers and libraries are both version 3.0.0.

---

## 🙏 Credits
- Game code: [Your Name Here]
- SFML: [https://www.sfml-dev.org/](https://www.sfml-dev.org/)
- Sound effects: [Freesound.org](https://freesound.org/) or your own creations
- Font: Arial (Microsoft)

---

## 📸 Screenshots
Add screenshots of your game here!

---

## 📄 License
This project is for educational and personal use. See SFML's license for details on the library.
