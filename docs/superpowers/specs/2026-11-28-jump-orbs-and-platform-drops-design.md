# Jump orbs and platform drops

## What players get

- Every successful jump leaves an orb at the takeoff position, even with no horizontal input. Chain jumps leave independent orbs. Keep the existing team colors, 22-unit diameter and 1.75-second fade. Air dives already leave the same effect and will continue to do so; a new grounded platform drop does not spawn an orb.
- The ball can deflect off **either team's** orbs regardless of its last touch. Each orb **disappears on its first deflection**. It otherwise fades out as before. Orb contact can turn the ball but cannot add speed, increment the player-hit chain, award touch or goal credit, or change a player's Heating Up or quip streak. Players can move through orbs.
- Double-tap Down on a marked floating platform to drop through that platform only. Ignore it for that player until their body clears it. Other platforms, the arena floor, goal structures, and walls stay solid; the ball still collides with the platform. Double-tap Down while airborne still dives. Preserve the normal jump priority when both inputs arrive on the same tick as a grounded drop request.

## Approach

Keep a single authoritative orb list in the fixed-tick match state and render from it. Use a swept circle contact along the ball's travel so a fast ball cannot tunnel through an orb. Reflect its velocity at the contact normal without a launch multiplier, consume the struck orb immediately, and continue the remainder of the tick. Treat an orb as a passive obstacle, not a player or goal: preserve the existing earlier-touch/goal-line-save rule when an orb is nearby. Do not consume an orb just because it spawned around a ball already inside it; require a new incoming crossing. A carried ball ignores orbs until released; a launched ball can deflect as from other passive obstacles. Freeze orbs with the match while paused and clear them on kickoff/rematch.

Rejected: keep physics in the rendered effect or maintain separate visual and collision lifetimes. That would make expiry and hit order depend on render rate and could leave a visible orb after it already popped. For drop-through, mark eligible floating layout pieces explicitly instead of disabling platform collision for an entire timer; a quick drop should still land on a platform immediately below, and the goal structures must remain solid. This is not a blanket conversion to one-way platforms—jumping into one from below behaves as before.

## Verification

Test neutral and directional jump spawning, pause and expiry, bounces against both colors, a single-use bounce at high speed, no extra speed or player credit, an orb spawned overlapping the ball, and a real goal-line player touch near an orb. Test player-only drops from marked platforms with another platform directly below, unchanged floor/goal-structure collisions, and the existing airborne dive. Use the regular simulation and view tests, then check the feel in a live demo separately.
