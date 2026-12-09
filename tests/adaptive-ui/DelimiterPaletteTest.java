package org.nativelisp.studio;

import java.util.HashSet;

public final class DelimiterPaletteTest {
    private static void check(boolean value, String reason) {
        if (!value) throw new AssertionError(reason);
    }
    private static void invalid(String input) {
        try {
            DelimiterPalette.parse(input);
            throw new AssertionError("Invalid color accepted: " + input);
        } catch (IllegalArgumentException expected) {}
    }
    public static void main(String[] args) {
        for (boolean dark : new boolean[]{true, false}) {
            int background = dark ? DelimiterPalette.DARK_BACKGROUND : DelimiterPalette.LIGHT_BACKGROUND;
            for (int preset : new int[]{DelimiterPalette.SPECTRUM, DelimiterPalette.OCEAN, DelimiterPalette.ORCHID}) {
                int[] colors = DelimiterPalette.preset(dark, preset);
                HashSet<Integer> distinct = new HashSet<>();
                for (int depth = 0; depth < DelimiterPalette.CYCLE; depth++) {
                    int color = DelimiterPalette.color(colors, dark, depth);
                    check(DelimiterPalette.readable(color, background), "Preset contrast: " + DelimiterPalette.hex(color));
                    check(distinct.add(color), "Nested levels must be distinguishable");
                    check(color == DelimiterPalette.color(colors, dark, depth + 40), "Palette must cycle deterministically");
                    check(color == DelimiterPalette.parse(DelimiterPalette.hex(color)), "Hex round-trip");
                }
                check(DelimiterPalette.readable(DelimiterPalette.color(colors, dark, -1), background), "Unmatched delimiter must be readable");
                colors[0] = 0;
                check(DelimiterPalette.preset(dark, preset)[0] != 0, "One editor must not mutate presets for others");
            }
            check(DelimiterPalette.preset(dark, DelimiterPalette.OFF) == null, "Off means no color spans");
            check(!DelimiterPalette.readable(background, background), "Matching background cannot be a delimiter color");
        }
        check(DelimiterPalette.parse(" 334455 ") == 0xff334455, "Accept plain hex and exterior spacing");
        for (String value : new String[]{"", "#123", "#12345678", "##123456", "0x334455", "#gg1234", "#12 345"}) invalid(value);
        check(DelimiterPalette.preset(false, 99)[0] == DelimiterPalette.preset(false, DelimiterPalette.SPECTRUM)[0],
            "Corrupt preset falls back to default");
        System.out.println("PASS: delimiter palettes, light/dark contrast, depth cycling, and safe customization");
    }
}
