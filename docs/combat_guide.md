# Batman & Robin PS1 Combat and Combos

The US PS1 release (SLUS-00393) has seven combos each for Batman, Batgirl, and Robin. You can practice the inputs in open space.

## How to fight

1. **Tap and release L2** to enter the fighting stance. Then **press L2 again and hold it** through the entire combo.
2. Follow the arrows one step at a time. Release the face buttons between steps. Use the notation below for inputs that take more than one button press.
3. Enter the next step while the current attack is playing. Once the next attack starts, enter the following step. The game can buffer one attack ahead. Entering another valid step while that slot is full or waiting until the hero returns to idle resets the combo.

To practice as Batman, try `□ → △ → (× + ○)`. The fighting stance automatically turns your hero toward a nearby eligible enemy.

## Button notation

Anything inside square brackets counts as one combo step. Enter the whole gesture quickly.

| Input | What to press |
| --- | --- |
| `(× + ○)` | Press both buttons together and hold them briefly. |
| `[□ > △]` | Press Square, then add Triangle while keeping Square held. The same rule applies to `[× > △]`. |
| `[△, △]` | Tap Triangle twice, releasing it between taps. The same rule applies to `[○, ○]`. |
| `[(□ + △), (□ + △)]` | Press both buttons together, release both, then press both together again. |

## Combo list

### Batman

- `□ → □ → □ → △`
- `□ → □ → △ → □`
- `□ → △ → (× + ○)`
- `△ → □ → △ → ×`
- `□ → △ → △ → □ → ○ → [□ > △]`
- `○ → ○ → (× + ○) → □ → ○ → □ → △ → [□ > △]`
- `△ → ○ → × → × → □ → ○ → △ → □ → (× + ○)`

### Batgirl

- `○ → × → △`
- `□ → △ → △`
- `□ → △ → (× + ○)`
- `× → ○ → × → (× + ○)`
- `× → △ → □ → (△ + ○)`
- `△ → □ → × → △`
- `○ → △ → × → (× + ○) → [(□ + △), (□ + △)]`

### Robin

- `□ → [△, △]`
- `△ → [□ > △]`
- `□ → □ → (× + ○)`
- `○ → □ → △ → (□ + △)`
- `× → [△, △] → □ → [○, ○]`
- `△ → [× > △] → ○ → (□ + △)`
- `○ → ○ → (× + ○) → □ → [△, △] → [○, ○]`

## Standalone attacks

All three heroes can attack with `△`, `□`, `○`, or `×` on their own. Each hero also has three standalone two-button attacks. Keep L2 held for these inputs too.

| Hero | Two-button attacks |
| --- | --- |
| Batman | `△ + ○`, `□ + ×`, `□ + △` |
| Batgirl | `× + ○`, `□ + △`, `△ + ○` |
| Robin | `× + ○`, `□ + ×`, `△ + ○` |

## How the game reads a combo

The controller scripts turn physical button patterns into commands. The game matches the sequence so far against the start of each combo and picks the first match, so every accepted step can start or queue an attack immediately. A command that fits no continuation is dropped. Animation events control when the next attack can play and when hit detection is active. [Controller scripts](../src/reimpl/core/pad.c#L382) · [Combo matching](../src/reimpl/overlay2/player.c#L5289) · [Animation events](../src/reimpl/mocap/mocap.c#L829) · [Hit detection](../src/reimpl/overlay2/damage.c#L470)

The original overlay also contains two unused button patterns, `□ → △ → △` and a rolling `△ → □ → △`, at `0x8008FB44` and `0x8008FBF0`. Neither pattern is referenced by a playable character's controller table.
