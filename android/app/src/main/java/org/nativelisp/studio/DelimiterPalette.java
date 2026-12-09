package org.nativelisp.studio;

/** Paint values only: the LAXIS scanner owns nesting, pairs and source positions. */
final class DelimiterPalette {
    static final int CYCLE = 4;
    static final int SPECTRUM = 0, OCEAN = 1, ORCHID = 2, CUSTOM = 3, OFF = 4;
    static final int LIGHT_BACKGROUND = 0xfff5f7fa, DARK_BACKGROUND = 0xff15181e;
    private static final int[][] LIGHT = {
        {0xff1465b0, 0xff8a4a00, 0xff6d37ac, 0xff11664c},
        {0xff00647b, 0xff2746aa, 0xff106752, 0xff69469a},
        {0xff872678, 0xff5b42ad, 0xffa14125, 0xff34633b}
    };
    private static final int[][] DARK = {
        {0xff8bc8ff, 0xffffd27b, 0xffddb8ff, 0xff8de7c0},
        {0xff73e0ed, 0xffacb9ff, 0xff8ee5ba, 0xffd0adff},
        {0xffff99dc, 0xffc2b0ff, 0xffffb49c, 0xffa8e7af}
    };

    static int[] preset(boolean dark, int choice) {
        if (choice == OFF) return null;
        int[][] palettes = dark ? DARK : LIGHT;
        return palettes[choice >= 0 && choice < palettes.length ? choice : SPECTRUM].clone();
    }

    static int color(int[] palette, boolean dark, int depth) {
        if (depth == -1) return dark ? 0xfffca5a5 : 0xffa31937;
        return palette[depth % CYCLE];
    }

    static int parse(String text) {
        String value = text.trim();
        if (value.startsWith("#")) value = value.substring(1);
        if (!value.matches("[0-9a-fA-F]{6}")) throw new IllegalArgumentException("Use six hex digits, e.g. #1465B0.");
        return 0xff000000 | Integer.parseInt(value, 16);
    }

    static String hex(int color) {
        return String.format(java.util.Locale.ROOT, "#%06X", color & 0x00ffffff);
    }

    static boolean readable(int color, int background) {
        double a = luminance(color), b = luminance(background);
        return (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05) >= 4.5;
    }

    private static double luminance(int color) {
        return 0.2126 * linear((color >>> 16) & 255)
            + 0.7152 * linear((color >>> 8) & 255)
            + 0.0722 * linear(color & 255);
    }

    private static double linear(int value) {
        double channel = value / 255.0;
        return channel <= 0.04045 ? channel / 12.92 : Math.pow((channel + 0.055) / 1.055, 2.4);
    }

    private DelimiterPalette() {}
}
