# PVZ Game Manual Test Checklist

## Scope

This checklist validates recent refactors:
- resource-driven UI and entity rendering
- animation integration for plants and zombies
- ownership migration to `unique_ptr`
- gameplay stability after architecture changes

## Pre-Run

- Build configuration: `Debug | x64`
- Ensure `res/` assets are present
- Launch executable from project root (so relative `res/...` paths resolve)

## 1) UI and Resource Rendering

- [ ] Background renders from `res/Background.jpg`
- [ ] Plant cards use resource-based visuals (not fallback circles)
- [ ] Shovel button icon renders correctly
- [ ] Wave and sun UI text still visible and readable

## 2) Plant Animation and Behavior

- [ ] `Peashooter` shows frame switching while idle
- [ ] `Peashooter` fires bullets on cooldown
- [ ] `Sunflower` shows animated appearance and periodically creates sun
- [ ] `SnowPea` shows animated appearance and fires ice bullets
- [ ] `Wallnut` switches to damaged visuals as HP drops
- [ ] `CherryBomb` transitions from idle to explosion visual
- [ ] `PotatoMine` transitions idle -> armed -> explosion visual

## 3) Zombie Animation and State Switching

- [ ] `NormalZombie` alternates walk frames while moving
- [ ] `NormalZombie` switches to attack frame while eating
- [ ] `ConeZombie` uses walk frame while moving
- [ ] `ConeZombie` switches to attack frame while eating
- [ ] `BucketZombie` uses walk frame while moving
- [ ] `BucketZombie` switches to attack frame while eating

## 4) Combat and Gameplay Logic

- [ ] Bullet-zombie collision still applies damage
- [ ] Ice bullet applies slow effect to zombies
- [ ] Zombie-plant collision triggers eating state and periodic damage
- [ ] Wave system spawns real zombies per wave
- [ ] Win condition triggers after all waves and no alive zombies
- [ ] Lose condition triggers when zombie reaches left boundary

## 5) Interaction and Controls

- [ ] Card selection/selection cancel works
- [ ] Plant placement cost and cooldown enforcement works
- [ ] Sun pickup increments sun resource correctly
- [ ] Shovel mode toggles and removes plant correctly
- [ ] Pause/Resume (`P`) works
- [ ] Reset (`R`) fully resets state

## 6) Audio and Feedback

- [ ] Main BGM starts automatically after launching gameplay
- [ ] Main BGM pauses/resumes with `P`
- [ ] Win/Lose BGM can be heard when match ends
- [ ] Bullet hit SFX plays on normal hit
- [ ] Ice bullet hit SFX plays on slow hit
- [ ] Zombie bite SFX plays while eating plants (no harsh spam)
- [ ] Place-plant and collect-sun SFX play on interaction
- [ ] CherryBomb/PotatoMine explosion SFX trigger on blast
- [ ] Press `M` to mute all audio, press `M` again to restore previous BGM
- [ ] Press `[` and `]` to decrease/increase master volume in visible steps
- [ ] Press `-` and `=` to decrease/increase BGM volume in visible steps
- [ ] Press `,` and `.` to decrease/increase SFX volume in visible steps
- [ ] Top-right audio HUD reflects mute state and current master volume
- [ ] Quit and relaunch game: mute + volume settings persist from last session
- [ ] Audio HUD `CFG` shows `NEW` on first run, then `OK` after config file exists

## 7) Hit Feedback (Visual Feel)

- [ ] Plant flashes and shakes briefly when being eaten
- [ ] Wallnut triggers stronger visual feedback when crossing HP damage stages
- [ ] Zombie flashes white on normal hit
- [ ] Zombie flashes ice-blue on ice bullet hit
- [ ] Zombie shows slight knockback response on hit (without trajectory glitches)

## 8) Stability and Memory-Oriented Checks

- [ ] No crash when many bullets/suns/plants/zombies are active
- [ ] Removing dead entities does not cause visual artifacts or invalid behavior
- [ ] Restart (`R`) after heavy combat does not crash
- [ ] Multiple wave transitions complete without leaks/crashes (manual observation)

## 9) Fallback Safety (Optional)

Temporarily rename one asset file to verify fallback drawing:
- [ ] Game does not crash on missing asset
- [ ] Corresponding entity/card uses fallback rendering path

## Quick 3-Minute Smoke Pass

- [ ] Place `Sunflower + Peashooter + Wallnut`
- [ ] Let one zombie reach plant line and observe attack switch
- [ ] Collect sun, place `SnowPea`, verify slow effect
- [ ] Trigger `CherryBomb` or `PotatoMine` explosion
- [ ] Press `P` and `R` once each and verify no abnormal behavior
