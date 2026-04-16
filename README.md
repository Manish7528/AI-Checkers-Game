# AI-Checkers-Game
AI-based Checkers game in C++ using SFML with Minimax and Alpha-Beta Pruning, featuring power-ups and advanced gameplay mechanics.
# 🎮 AI-Based Checkers Game with Power-Ups

## 📌 Project Overview

This project is a fully functional **Checkers (Draughts) game** developed in **C++ using SFML**, enhanced with advanced gameplay features and an intelligent AI opponent.

The AI is implemented using the **Minimax Algorithm with Alpha-Beta Pruning**, making it capable of strategic decision-making. The game also introduces unique **power-ups** such as Archer, Bomber, and Wizard, adding complexity and fun to traditional checkers.

---

## 🚀 Features

* 🤖 **Player vs AI Mode** (Adjustable difficulty)
* 👥 **Player vs Player Mode**
* ⚡ **Power-Ups System**

  * Archer (Long-range attack)
  * Bomber (Explosive capture)
  * Wizard (Teleport ability)
* 👑 **King Promotion System**
* 🔄 **Undo Functionality**
* ⏱️ **Game Timer System**
* 🎯 **Score Tracking System**
* 🎨 **Interactive UI using SFML**
* 🧠 **Smart AI using Minimax + Alpha-Beta Pruning**

---

## 🧠 DSA & Algorithms Used

This project demonstrates strong usage of Data Structures and Algorithms:

* 🌳 **Game Tree (Implicit Tree Structure)**
* 🔁 **Recursion (Minimax Algorithm)**
* ✂️ **Alpha-Beta Pruning (Optimization)**
* 🧠 **Hashing (Transposition Table using unordered_map)**
* 🔄 **Backtracking (State Restoration)**
* 📦 **Vectors (Dynamic Arrays)**
* 📊 **Sorting (Move Ordering Optimization)**
* 🧮 **Evaluation Function (Heuristic Scoring)**

---

## 🛠️ Technologies Used

* **C++**
* **SFML (Simple and Fast Multimedia Library)**
* **STL (Standard Template Library)**

---

## ▶️ How to Run the Project

### 1. Install SFML

Download and install SFML from the official website.

### 2. Compile the Code

Use a C++ compiler (like g++):

```bash
g++ main.cpp -o game -lsfml-graphics -lsfml-window -lsfml-system
```

### 3. Run the Game

```bash
./game
```

---

## 🎮 Controls

* 🖱️ Mouse Click → Select and move pieces
* ⌨️ Press **U** → Undo last move

---

## 🧩 Game Mechanics

* Only valid moves are allowed based on game rules
* Captures are mandatory when available
* Multi-capture moves give bonus points
* Power-ups introduce special abilities:

  * **Archer** → Can shoot enemies from distance
  * **Bomber** → Explodes on capture
  * **Wizard** → Can teleport

---

## 📈 AI Logic

The AI evaluates board states using a heuristic function and explores possible moves using:

* **Minimax Algorithm**
* **Alpha-Beta Pruning**
* **Move Ordering Optimization**
* **Memoization (Transposition Table)**



## 📌 Future Improvements

* Multiplayer over network
* Better UI animations
* Sound effects
* Machine Learning-based AI

---

## 👨‍💻 Author

Manish Kumar 



## ⭐ Acknowledgment

This project was developed as part of academic work to demonstrate the application of **Data Structures, Algorithms, and AI in game development**.

---
