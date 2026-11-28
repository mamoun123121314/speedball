# Six arenas and a local map vote

## Player experience

Keep the existing arena, called Default here, first and unchanged. After character selection, keep the joined seats and continue the current lobby track without restarting it. Each seat starts on Default, browses six named miniatures with left/right and confirms its own vote. Show player numbers as well as team colors so two teammates can distinguish their votes. Proposed behavior: allow a confirmed player to unlock with Back until the last vote locks; if an input disconnects before then, do not count it as a confirmed vote or start a short-handed match. Use existing lobby disconnect handling to re-establish a complete lineup.

When all seats lock, count one vote per player, not per team. Highest count wins (including 2–1–1); choose uniformly among tied leaders, never among all six unless all six actually tie. Briefly identify the winner before kickoff. Proposed: rematch reuses that arena; returning to character selection starts a fresh vote.

## Layouts

Use `references/images/map_*.png` as the geometry references. The outer health meters are HUD, not goal posts. Apply the existing slow effect at goal approaches, not at warp exits merely because they are openings.

| Arena | Distinguishing geometry and rules |
|---|---|
| Default | Preserve existing platform coordinates, side goals, smog, central top/bottom warp and kickoff. |
| Open | No platforms. Use Default's side goal mouths, heights, ownership and smog; do not turn the floating circles into goals. Closed floor and ceiling. |
| Three Platforms | Two separated upper platforms over one long lower platform. Side goals below the meter ledges; wide central floor/ceiling warp. Match the high side passages in the reference rather than extending walls across them. |
| Four Platforms | Two staggered pairs, lower pair farther apart. Recessed side goals with smog; closed floor and ceiling. |
| Five Platforms | Two upper, two short outer and one low central platform. Back-to-back goals beneath the central platform, entered from opposite sides. Green defends the left-facing mouth, Purple the right-facing mouth. Two independent same-column floor/ceiling warp pairs. |
| Vertical | Central platform, two upright obstacles and lower goal dividers. Four horizontal goal mouths: either green mouth on the left awards Purple one goal, either purple mouth on the right awards Green one goal. These mouths never warp the ball. Preserve the uncolored open lanes, including the lower left/right passage, as paired travel routes separate from the goals. |

Map-authoring convention: pair opposite uncolored boundary gaps at the same coordinate; preserve offset and velocity for both ball and players. Use drawn walls to bound each lane. Proposed kickoff rule: centered, stationary ball on a neutral supporting surface when available (floor on Open); where center is a gap, use the centered lower platform if available, otherwise the nearest neutral platform with a safe resting point. Set mirrored, unobstructed team spawns independently of goal location.

## Approaches

Recommended: define each layout once in compiled arena data. Physics, match reset, rendering and miniature previews consume the same solids, goal segments (including orientation and defending team), warp pairs, smog regions and spawns. Alternative: special-case each map in physics and rendering. That would make a first mockup cheap but duplicate decisions about where an opening begins or ends. No external map editor, file format or new dependency is needed for these six fixed maps.

## Constraints and checks

Keep local 1v1/2v2, both aspect ratios, existing movement and scoring attribution, Heating Up and first-to-three rules. The arena must stay entirely visible. Do not infer scoring team from ball X on central or vertically entered goals; use the crossed mouth. Keep goal-line contact ordering, including saves, before finalizing a score.

Test each mouth from the playable side and each warp pair in both directions for ball and player; test adjacent solid edges, kickoff/reset safety, mirrored scoring credit and unchanged Default behavior. Exercise 1v1 splits, 2–1–1, 2–2 and four-way ties with controllable randomness. Verify keyboard/controller voting, uninterrupted lobby music, rematch and both viewport shapes. Compare the six previews and playable layouts with the references in a demo. Desktop results alone do not qualify Pi performance.
