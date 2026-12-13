# Colossal Cave room overlay artwork

The built-in imagegen tool generated the transparent PNG masters in `sprites/masters/`. The review copies in `sprites/review/` preserve the original aspect ratio and alpha on a 192 × 192 pixel canvas.

## Original overlays

Each subject prompt was appended to this shared prompt.

```text
Use case: stylized-concept. Original isolated game room-overlay sprite, composed as a standalone cutout for a 360-pixel round-screen cave adventure review. Gritty cinematic painterly realism, convincing textures, restrained earthy mineral colors, warm muted cave-lamp top-left key light and soft readable form shadows. The entire sprite is visible with ample transparent margin all around. Bold silhouette, readable at 80 px. Render on genuine transparent alpha. No environment, floor, floor shadow, surrounding objects, typography, icon frame, UI, or watermark.
```

### `blocking-snake.png`

```text
A very large dark olive and bronze cave snake blocking a passage, broad serpentine coil at the base, raised head with subtle hoodlike neck and an alert, imposing pose. Ground-level three-quarter front view, entire sinuous body contained in frame. Snake alone.
```

### `live-dragon.png`

```text
A broad, low-slung wingless cave dragon, with a tapered wedge-shaped head, two short swept-back bone horns, rough dark moss-green scales, ochre throat plates, a row of gnarled umber dorsal scales, and four clawed legs. Low watchful squat, head slightly raised and turned three-quarters toward camera, tail curving visibly behind. The silhouette is wide and compact enough for a low canyon. No rug, fire or prey.
```

### `standing-troll.png`

```text
One full-bodied standing cave troll, hulking and stooped with slate-gray granite-like skin, long strong arms, gravel-textured face, a coarse weathered brown waist wrap. Three-quarter frontal stance guarding the path, sturdy broad silhouette, both feet planted on the same implied plane. No bridge, weapon, or rocks.
```

### `aggressive-bear.png`

```text
A muscular, large shaggy dark honey-brown cave bear with a charcoal snout, pale tan eyebrow ridge, a patch of lighter shaggy fur across the breast, and heavy claws. Full body, three-quarter angle toward camera, forepaws planted in a braced warning stance, mouth open in an angry roar. No chain, collar, blood, or props.
```

### `encounter-dwarf.png`

```text
One full-body bearded dwarf with a broad low stance, a black beard with streaks of gray, threadbare dark brown wool tunic, damp charcoal cowl pushed back, worn leather boots, deep-set suspicious eyes. Arms readily visible and a grim practical expression, three-quarter front view, both feet visible. Keep the look folkloric and grounded, simple readable silhouette. No raised weapon, no helmet, no torch.
```

### `bearded-pirate.png`

```text
One full-body furtive bearded pirate, older man of strong build with unkempt dark brown beard, deep-set wary eyes, worn black tricorn, weathered rust-colored long coat and heavy scuffed boots. Three-quarter view turning as if about to slip away, hands visible with no prop. Distinct readable silhouette. No chest, no ship, no weapon.
```

### `figure-silhouette.png`

```text
One full-body distant human silhouette to composite into a far-off cave window. Near-black charcoal, very subtle cool gray edge illumination. A quiet anonymous human figure standing upright in three-quarter profile, simple outline made readable, no identifiable face and no elaborate costume. The surrounding pixels are clear transparent alpha. No frame, window or shadow on the ground.
```

### `seedling.png`

```text
A lone small fantasy bean seedling designed as a repeatable plant life stage. Moss green lobed broad leaves with pale golden veins and a light olive stem. A thumb-high central stem with a few short leaves bends slightly from the base, complete to the lowest root point. Side-on view, no soil or stone.
```

### `dust-inscription-decal.png`

```text
A low, wide atmospheric overlay decal, a sparse handful of shallow irregular strokes scratched through a thin scattering of fine rust-brown cave dust from a slight top-down angle. Abstract distressed markings imply a hurried message with no actual glyphs or readable words. Actual dust grains softly fade individually into transparent alpha. No plaque, background, stone slab, square panel, solid field, or ambient floor shadow.
```

## Fallen dragon

`live-dragon.png` was the identity reference.

```text
Use case: identity-preserve. Original isolated cave-adventure room-overlay sprite. Reference image: preserve this exact broad wingless dragon's moss-green armored scales, ochre breast plating, short bone horns, reddish dorsal spines, body proportions and light from the upper left. Change the pose: this same dragon has fallen and lies motionless on its side, eye fully closed, head and tail resting low, claws slack. Side-on head at right, entire body visible, wide compact silhouette. True transparent alpha and generous padding. No scenery or ground, no ambient floor shadow, no rug, no fire, no blood or wounds, no labels or framing.
```

## Bear poses

`aggressive-bear.png` was the identity reference. Each state prompt was appended to this shared prompt.

```text
Use case: identity-preserve. Original cave-adventure room-overlay sprite. The supplied image is a subject identity reference only. Keep that exact large brown bear's dark honey-brown shag, charcoal muzzle, pale tan eyebrow ridge, and cream chest patch. Painterly cinematic texture, soft warm lamp key from upper left; no halo or fringe around subject. Full body entirely visible and centered with clear padding. Cut around the individual fur strands; everything outside the bear silhouette is fully transparent alpha. No scenery, props, collar, chain, cast shadow, framing or text.
```

### `calm-seated-bear.png`

```text
The bear sits on its haunches with front paws on the ground, mouth gently closed and head held neutrally, watchful but completely calm, three-quarter frontal gaze.
```

### `freed-bear.png`

```text
The bear walks in a relaxed four-legged gait, one front paw deliberately lifted as it sets off, mouth gently closed. Side-on three-quarter view with the head pointing right and a heavy, easy stride. Its silhouette and gentle expression must distinguish it from a bear in a braced threat stance.
```

## Plant growth stages

`seedling.png` was the identity reference. Each state prompt was appended to this shared prompt.

```text
Use case: identity-preserve. A single original full-height fantasy bean plant cutout for a realistic painterly cave-adventure overlay. Use the input image as a species and palette reference. Keep the seedling's distinctive moss-olive broadly lobed heart-shaped leaves, pale gold veins, richly ridged light olive stem, and muted warm cave lamp light. Growth is believable and each curved branch is clearly legible. Side-on view, the entire plant from small exposed root point to tip in frame. Entire surrounding field is truly transparent alpha including between leaves. No soil, cave walls, stone, ambient shadow, text or icon frame.
```

### `12-foot-plant.png`

```text
An intermediate twelve-foot stage, a stout climbing stalk with a subtle S-shaped bend, about five generous leaves branching alternately and a broad top cluster. Distinct leaves extend clearly to either side, medium-tall and much larger than the seedling.
```

### `hole-height-plant.png`

```text
The final enormous towering stage, a strongly vertical twisted climbing stalk with closely repeating muscular joints and seven or eight alternating large lobed leaves going up its stem like uneven natural steps. Narrow, visually extended silhouette with a leading climbing tip and a few hooked tendrils near the very top.
```
