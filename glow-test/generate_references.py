"""Build the small context references from their intended 2D layouts, not GPU output.

Run with Python and Pillow after intentionally changing a scene.
"""

from pathlib import Path

from PIL import Image


ROOT = Path(__file__).parent / "input"
BLACK = (0, 0, 0, 255)
BLUE = (0, 0, 255, 255)
RED = (255, 0, 0, 255)
GREEN = (0, 255, 0, 255)


def rectangle(image, bounds, color):
    # Scene coordinates have a lower-left origin; PNG rows run top-down.
    x, y, width, height = bounds
    top = image.height - y - height
    image.paste(color, (x, top, x + width, top + height))


panels = Image.new("RGBA", (128, 96), BLACK)
rectangle(panels, (16, 16, 40, 64), (255, 64, 0, 255))
rectangle(panels, (72, 16, 40, 64), (0, 128, 255, 255))
panels.save(ROOT / "context-vertex_colors-ref.png")

blending = Image.new("RGBA", (128, 96), BLUE)
rectangle(blending, (8, 16, 32, 64), (255, 0, 255, 255))
rectangle(blending, (48, 16, 32, 64), RED)
rectangle(blending, (88, 16, 32, 64), (255, 0, 255, 255))
blending.save(ROOT / "context-draw_state_override-ref.png")

# Use the original project test image, never a captured render or replacement.
# Painter's order describes the intended occlusion independently of the test's
# near-first draw order. Presentation magnifies each offscreen texel 2x.
offscreen = Image.new("RGBA", (128, 96), BLACK)
rectangle(offscreen, (48, 32, 64, 48), RED)
with Image.open(ROOT / "AngryCat.png") as angry_cat:
    offscreen.paste(angry_cat.resize((64, 64), Image.Resampling.NEAREST), (16, 16))
offscreen.resize((256, 192), Image.Resampling.NEAREST).save(
    ROOT / "context-render_to_texture-ref.png"
)

cleared = Image.new("RGBA", (128, 96), BLUE)
rectangle(cleared, (32, 16, 64, 64), RED)
rectangle(cleared, (32, 48, 64, 32), GREEN)
cleared.save(ROOT / "context-masked_clear-ref.png")
