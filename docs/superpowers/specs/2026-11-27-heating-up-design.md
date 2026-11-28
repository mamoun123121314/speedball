# Heating Up and Power Shot

## Intent and scope

Reward the individual who scores twice in a row, in local 1v1 or 2v2, with one timing-based trick shot per match. Do not change the three-goal win condition, normal hit momentum, or ordinary ball gravity.

## Approaches

- **Chosen: catch, then tap to fire.** Release the Power Shot control once to ignite, then catch the ball while the fire burns. A fresh press and release after the catch fires it. No need to hold a button while chasing the ball. A ten-second aiming limit prevents stalling.
- **Not chosen: allow pre-holding before the catch.** It would permit a quicker release on contact, but would require players to time a held button while moving and could fire accidentally on the capture tick.

## Rules and presentation

- A player earns Heating Up after two consecutive credited goals by that same seat. A teammate's goal breaks the streak just like an opponent's. Credit the last player to hit the ball if it enters the opposing goal. Own goals and untouched goals still count for the appropriate team but break the personal streak and do not award personal credit. Clear last touch at kickoff. The power shot counts as a touch by its shooter.
- Show one peripheral flame per active player, labeled by their existing `P1`–`P4` number and arranged on their team's side. The icon starts gray, lights up when the charge is earned, and goes gray when it is spent. **One activation per player per match.** An earned, unspent charge survives ordinary goals; new matches and rematches reset it. No charge carries into a new match.
- Proposed bindings: `F` for the WASD layout, keypad `0` or `/` (slash key) for the arrow layout's Power Shot, and controller west face button (`X` on Xbox). Show the binding in the controls. One press and release with an available charge spends it and visibly ignites the player for **five seconds of active play**. The player can still move, jump, dash and dive. If the countdown ends without ball contact, the flames fizzle with no refund.
- On ball contact before the fire timer expires, instead of a normal rebound the ball attaches at a safe point beside the player. Suspend the player and freeze their facing; only that player and the ball are held. Other players remain free to move but cannot hit the held ball. Display the aiming arrow and a **ten-second active-play countdown**. The arrow continuously sweeps from 90° below to 90° above the stored facing direction and back, beginning at straight ahead. Aim with timing, not with movement input.
- A fresh tap after the catch fires on release using the direction shown at that instant. A button already down before capture does not qualify. At the existing ball speed cap, the shot travels straight without gravity until the first solid collision or player impact; it can score normally and keeps its trajectory through a wrap portal. Resume ordinary ball behavior after impact. If the aiming timer expires instead, unfreeze the player and return the ball to normal play with no launch impulse and no refund. A pause freezes both timers and aiming; resuming must not fire from stale input. An ordinary goal clears active flames and held aim state.

## Verification

Headless tests exercise separate seat attribution, teammate interruption, own goals, one activation per match, active-play fizzle after five seconds, ten-second drop, fresh-press shot release, angle mirroring, pause and controller-loss handling, and straight capped travel through the normal collision and goal solver. Check the labeled indicators, fire and arrow at both display ratios without obscuring either goal.
