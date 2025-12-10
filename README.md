# Marble Game

A 3D marble rolling game built with OpenGL and GLUT, demonstrating several key graphics programming concepts.

## Technical Features

This project demonstrates the following six topics:

1. **Ball Rolling** — The marble rotates realistically based on its movement direction and speed, with rotation matrices updating each frame using accumulated angular velocity.

2. **Ball Bouncing** — When the marble hits walls or obstacles, it bounces off with velocity reflection and configurable energy loss (restitution) for natural physics.

3. **Loading OBJ Files** — Level geometry and decorative objects can be loaded from OBJ files using the built-in OBJ loader, supporting vertices, normals, and texture coordinates.

4. **Normal Calculation on a Mesh** — Normals are computed for all loaded meshes (both face normals and smooth vertex normals) to ensure proper lighting and shading.

5. **Texture Mapping** — The marble, floor, and platforms use texture maps. Includes procedural texture generation for marble and checker patterns.

6. **Procedural Mesh Generation** — Level platforms and pathways are procedurally generated with configurable difficulty, giving each playthrough variety.

## Building

### Prerequisites

**Linux:**
```bash
# Ubuntu/Debian
sudo apt-get install freeglut3-dev libgl1-mesa-dev libglu1-mesa-dev

# Or use the makefile
make install-deps
```

**macOS:**
```bash
# Install Xcode Command Line Tools
xcode-select --install
```

### Compilation

```bash
# Build the game
make

# Build and run
make run

# Debug build
make DEBUG=1

# Clean build
make clean all
```

## Controls

| Key | Action |
|-----|--------|
| W / ↑ | Move forward |
| S / ↓ | Move backward |
| A / ← | Move left |
| D / → | Move right |
| Space | Jump |
| Q / E | Rotate camera |
| P | Pause |
| R | Reset position |
| G | Toggle debug info |
| V | Toggle wireframe |
| ESC | Quit / Pause |
| Enter | Start / Next level |

## Project Structure

```
marble-game/
├── Makefile
├── README.md
├── Source/
│   ├── main.cpp              # Game loop, input, rendering
│   ├── Marble.h/cpp          # Player-controlled sphere with rolling physics
│   ├── Level.h/cpp           # Level management (platforms, gems, portal)
│   ├── Platform3D.h/cpp      # Procedural platform generation
│   ├── Gem.h/cpp             # Collectible gems
│   ├── Physics.h/cpp         # Collision detection and response
│   ├── OBJLoader.h/cpp       # OBJ file parser
│   ├── MeshObject3D.h/cpp    # Render loaded meshes
│   ├── TextureManager.h/cpp  # Texture loading and procedural generation
│   ├── stb_image.h           # Image loading library (stub)
│   └── [base framework files from CSC 406]
├── bin/                      # Compiled executable
└── obj/                      # Object files
```

## Gameplay

- Navigate your marble through procedurally generated obstacle courses
- Collect gems scattered throughout each level for points
- Reach the exit portal to complete the level
- Avoid falling off the platforms (you have 3 lives)
- Levels get progressively harder with more gaps and complex platforms

## Implementation Details

### Ball Rolling Physics
The marble's rotation is tracked using an accumulated rotation matrix that updates each frame based on angular velocity. Angular velocity is calculated from linear velocity using the rolling constraint: ω = v / r, where the rotation axis is perpendicular to the movement direction.

### Collision System
- Sphere-plane collision for platform surfaces
- Sphere-AABB collision for walls and boundaries  
- Velocity reflection with configurable restitution (bounciness)
- Friction affects both normal and tangential velocity components

### Level Generation
Platforms are procedurally placed in a semi-random path:
- Platform sizes and gaps scale with difficulty
- Different platform types (flat, ramp, bridge, bumpy, moving)
- Gems placed automatically on platforms
- Portal placed on the final platform

### Texture System
- Supports loading from BMP files (stub stb_image)
- Procedural checker texture for platforms
- Procedural marble texture with sine-wave patterns

## Based On

This project extends the CSC 406 (3D Graphics) framework by Jean-Yves Hervé at the University of Rhode Island, adding game mechanics and the required technical features.

## Extending the Project

### Adding Custom Levels
Create OBJ files with your level geometry and load them using:
```cpp
OBJMesh mesh = OBJLoader::load("path/to/level.obj");
auto meshObj = make_shared<MeshObject3D>(pose, mesh);
```

### Adding New Platform Types
Extend the `PlatformType` enum and add generation logic in `Platform3D::buildMesh()`.

### Custom Textures
Download the full `stb_image.h` from https://github.com/nothings/stb for PNG/JPG support, then use:
```cpp
GLuint tex = TextureManager::loadTexture("path/to/texture.png");
```
