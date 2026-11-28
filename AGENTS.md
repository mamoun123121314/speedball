# Speedball Agent Guide

## Overview

The goal of this project is to create a simple and fun 2D arcade game called "Speedball". The game will be kind of like a hybrid pong / soccer / rocket league game, where it is player vs player (up to 2v2). Each player gets 3 bars in a health meter. There is a ball that spawns in the center of the map. The first team to score 3 goals (depleting the health meter) wins the round. There is a single goal post / slot on each side of the map. Surrounded by the goal post, is a cloud of smog, then when players entered, they move at 25% speed, making it more challenging the score a goal and slowing movement speed. There are three platforms spread around the map that players can traverse. The movement will consist of running and jumping. The player can jump as many times in the air as they want, but each jump accelerates the player, making the movement harder to control, but potentially rewarding, because collisions with the ball at higher speeds cause the ball to launch at higher speeds as well. The map will have a hole at the top and bottom, where if a player or the ball enters the hole, they go through to the opposite side (similar to pacman). Jumping causes a colored temporary trail, and a circle at the point of the jump that has a despawn timer (meaning the colors are temporary after the jump).

## Game Requirements

- Must support up to 2v2. So there are two modes: 1v1 and 2v2
- Winning the game consists of depleting the 3 health bar by a team scoring 3 goals.
- There should be a pause mode
- Add some sort of simple physics engine for calculating how the ball will bounce off walls, and how the ball gets launched when a player collides with it. If a player jumps, the ball will go farther and faster than hitting while walking / running. If the player has accumulated momentum from chain-jumping, that should make the ball launch faster.
- The game needs video settings that run in: 16:9 and 4:3 aspect ratio. We want to be able to play on retro styled monitors.
- There will be 4 characters to choose from. Their sprite images and assetts may be found found at: `assets/sprites` and `art/characters`. Their names are: Kurt (art/characters/03-oval-glasses), Scott (art/characters/02-spiked-hair), Chris (art/characters/04-tank-top), and Layne (art/characters/01-leather-jacket).
- Movement consists of walk/running, jumping, bouncing of walls, and jumping through the hole in the floor / ceiling
- For the map, several reference screenshots may be found in: `references/images`. I want to match the references very closely in terms of the color pallette and map design, using the character sprites I have provided.
- The game should have a soundtrack. I will provide a list of mp3 files that contain the soundtrack for the game. The mp3 files should be continuously shuffled during gameplay.
- Actions should hace short sound effects. For instance, we need to make sound for:
  - Jumping
  - colliding with the ball
  - scoring
  - dying (once all three goals are scored, losing team dies and characters disolve into pixel fragments).
- Each goal post should have a different color
- The jumping animations for each team should also be a color unique to each team.
- The floor of the map should have a bed of grass
- dying should cause the losing players to turn red and dissolve. Scoring causes the defending players to die. The round then resets. If all 3 health bars are lost, then they die, and their is a GAME OVER banner, declaring the winning team.
- keyboard should be supported in addition to controllers.

## Coding Requirements

- Use C/C++ to write the code
- Must be deployable on: Mac, Windows, and Small Linux distros that are commonly used on raspbery pi 3, 4, 5 and beyond.
- For the game engine and framework, please use the Hazel framework at: `extern/Hazel`
- For test driven development, use GTest to administer unit and regression tests.
- The game should support standard controller inputs. Similar to engines like steam, we need to be able to play the game with some sort of controller api to support a wide variety of bluetooth connected controllers, such as: 8bitdo, playstation, and xbox controllers.
- We need a test suite that leverages docker containers and github actions to test the different target environments and operating systms.
  - Ideally, if there is some sort of test bed container to emulate a raspberry pi, that would be a great test container as well.
