# Early inventory artwork

Generated with the built-in ImageGen tool. The full-resolution transparent PNG masters are in `sprites/masters/`. The 192 × 192 transparent PNG review previews are in `sprites/review/`. The previews retain the masters’ proportions on a centered transparent canvas.

## Keys

The initial prompt was

```text
Use case: stylized-concept. A single inventory sprite for a realistic painterly cave-adventure gallery: a pair of old worn brass and blackened iron skeleton keys on a simple steel loop. Distinct clean silhouette, both keys read clearly at thumbnail size, objects arranged slightly diagonally, painted realism with gritty restrained mineral colors and warm light from the upper left. Center it with clear padding. True transparent alpha; no ground, glow, backdrop, labels, or decorative framing.
```

The generated keys served as the edit reference for cleaning the haze from the transparent cutout.

```text
Use case: background-extraction. Input image is the edit target. Clean the cutout of the existing two antique skeleton keys on their steel ring for use as a reusable inventory sprite. Preserve the keys’ exact outline, spacing, material, colors, warm highlights, surface detail, and angle. Remove the residual cloudy gray and white background including the entire band of haze near the top, and make each hole in the keys and loop fully transparent wherever nothing solid overlaps it. Every area outside the solid metal should have zero alpha, with thin natural antialiasing at the material edges only. No shadows, white fill, ambient haze, new objects, or marks. Keep the keys centered with generous genuinely transparent padding on every side.
```

## Base sprites

Each generation used this prompt followed by its subject below.

```text
Use case: stylized-concept. Single original full-resolution inventory sprite for a realistic painterly cave adventure. Distinct silhouette readable at thumbnail size. Tactile painted realism, restrained earthy mineral colors, warm upper-left lantern light. Slightly top-down three-quarter view. Center the complete item with comfortable clear padding from every edge. Transparent alpha cutout with clean anti-aliased edges. All parts outside the object must be fully transparent, including the top edge and openings through the object. No floor, drop shadow, glow, haze, lettering, framing, or backdrop. Subject:
```

- `unlit` — A pre-electric brass cave lantern with one thick cylindrical glass chamber, arched black wire handle, wide round base, visibly dark chamber without flame. A compact utilitarian hiking lantern.
- `empty-cage` — An empty dome-shaped tan wicker bird cage, vertical woven ribs and round woven base, small latched side door and carrying loop. Relatively open construction with plenty of empty space so a little bird could be seen through the ribs.
- `star-tipped-rod` — Slim black iron wand lying diagonally, with a large five-point rusty iron star securely fixed at the upper tip.
- `marked-rod` — Slim plain black iron rod lying diagonally with a thin rusty red diagonal mark near the blunt tip. Simple cylindrical profile without an attached ornament.
- `free-bird` — A small golden-brown wild songbird perched as if on the cave floor, with fine folded wings, an alert dark eye, a little pointed beak, and visible feet.
- `pillow` — One low square plum velvet pillow with restrained worn gold piping, flattened profile and corners that read clearly.
- `closed-clam` — One giant closed clam on its side, with a mostly symmetrical fan-shaped shell. The closed halves have light coarse ribs and a chalky weathered cream and sand-colored surface.
- `closed-oyster` — One giant closed oyster, with a rough irregular elongated charcoal-gray shell, asymmetrical knobby stacked layers and both halves closed.
- `stack-of-magazines` — A small loose stack of three faded pulp caving magazines with curled corners and a simple cave illustration on the top cover. No readable lettering.
- `food` — A rustic compact portion of trail food, a small crust of bread and a bit of hard cheese together in folded wax paper.
- `water` — A small squat clear glass bottle with sculpted shoulder and a cork stopper, visibly half full of clear pale blue water with a bright curved meniscus. No label. Glass should retain a subtle believable transparency.

## Matched sprite states

### Lit lantern

The unlit brass lantern master is the edit reference.

```text
Use case: precise-object-edit. The input is the unlit lantern sprite and edit target. Make the one existing lantern look lit by adding a small warm amber flame within its glass chamber and the corresponding warm reflections on the existing glass and metal. Preserve the exact lantern size, angle, silhouette, handle, shape of the glass and placement. The light must stay inside the silhouette, with no outer bloom or added floor, shadow, title, or frame. Keep the area outside the lantern fully transparent with clean alpha edges.
```

### Bird in wicker cage

The empty wicker cage master is the edit reference. The free bird master is the character reference.

```text
Use case: precise-object-edit. The first input is the empty wicker cage sprite and edit target, and the second input is the character reference for the little golden-brown bird. Show this little golden-brown bird clearly inside the same cage, seen in the gaps, its feet resting on the cage floor and its head clearly visible. The wicker ribs must occlude it where needed. Preserve the cage silhouette, position, angle, exact wicker structure, base, handle and color. Outside the cage and in gaps unoccupied by the bird, preserve true transparent alpha. Do not add glow, shadow, floor, framing, or labels.
```

### Empty bottle

The water bottle master is the edit reference.

```text
Use case: precise-object-edit. The input is the glass bottle of water sprite and edit target. Drain just the water and remove the meniscus. Keep the same worn clear glass body, cork stopper, pose, scale, outline, position, and existing highlights and shadows. The inside should read as air, with a subtle tint from the clear glass. Every area outside the bottle is transparent. No new objects, cast shadow, glow, frame, or label.
```

### Bottle of oil

The water bottle master is the edit reference.

```text
Use case: precise-object-edit. The input is the glass bottle of water sprite and edit target. Replace only the contents with rich amber-brown oil, with an obvious golden curved meniscus matching the original water level. Keep the same worn clear glass, cork stopper, pose, scale, outline, position, and highlights. Every area outside the bottle is transparent. No new objects, cast shadow, glow, frame, or label.
```
