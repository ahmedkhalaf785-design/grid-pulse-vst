# Arturia MiniLab 3 FL Studio Controller Script snippet for GRID PULSE
# Paste this inside FL Studio's MiniLab3Plugin.py right before an existing
# `elif plugin_name == ...:` block.
#
# Matches exact VST3 APVTS parameter indices 0..11 in Source/Parameters.h:
#   0: Cutoff      (Knob 1 - DAW CC 86)
#   1: Resonance   (Knob 2 - DAW CC 87)
#   2: Filter Env  (Knob 3 - DAW CC 89)
#   3: Decay       (Knob 4 - DAW CC 90)
#   4: Shape       (Knob 5 - DAW CC 110)
#   5: Detune      (Knob 6 - DAW CC 111)
#   6: Warmth      (Knob 7 - DAW CC 116)
#   7: Club Pump   (Knob 8 - DAW CC 117)
#   8: Sub Level   (Fader 1 - DAW CC 14)
#   9: Reverb      (Fader 2 - DAW CC 15)
#  10: Delay       (Fader 3 - DAW CC 30)
#  11: Output      (Fader 4 - DAW CC 31)

elif plugin_name == 'Grid Pulse':
    recognized_plugin = True

    PARAM_MAP = {
        '86': 0,   # Knob 1: Cutoff
        '87': 1,   # Knob 2: Resonance
        '89': 2,   # Knob 3: Filter Env
        '90': 3,   # Knob 4: Decay

        '110': 4,  # Knob 5: Shape
        '111': 5,  # Knob 6: Detune
        '116': 6,  # Knob 7: Warmth
        '117': 7,  # Knob 8: Club Pump

        '14': 8,   # Fader 1: Sub Level
        '15': 9,   # Fader 2: Reverb
        '30': 10,  # Fader 3: Delay
        '31': 11,  # Fader 4: Output

        '1': -1    # Mod Wheel passthrough
    }
