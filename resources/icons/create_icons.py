#!/usr/bin/env python3
"""
Simple script to create placeholder icon files for NexRoom
"""

import os
from pathlib import Path

# Create a simple placeholder PNG data (1x1 transparent pixel in base64)
TRANSPARENT_PNG = b'\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x00\x01\x00\x00\x00\x01\x08\x06\x00\x00\x00\x1f\x15\xc4\x89\x00\x00\x00\rIDATx\x9cc\xf8\x0f\x00\x00\x01\x00\x01\x00\x18\xdd\x8d\xb4\x00\x00\x00\x00IEND\xaeB`\x82'

# Icon files to create
icons = [
    'app_icon.png',
    'video_on.png',
    'video_off.png',
    'audio_on.png',
    'audio_off.png',
    'screen_share.png',
    'chat.png',
    'record.png',
    'settings.png',
    'leave.png',
    'minimize.png',
    'close.png'
]

# Get current directory
current_dir = Path(__file__).parent

# Create placeholder PNG files
for icon in icons:
    icon_path = current_dir / icon
    if not icon_path.exists():
        with open(icon_path, 'wb') as f:
            f.write(TRANSPARENT_PNG)
        print(f"Created {icon}")
    else:
        print(f"Skipped {icon} (already exists)")

print("Icon creation completed!")