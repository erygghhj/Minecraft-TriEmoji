package io.github.universalemoji.spigot;

import io.github.universalemoji.core.EmojiTextProcessor;
import java.util.ArrayList;
import java.util.List;
import org.bukkit.DyeColor;
import org.bukkit.block.Block;
import org.bukkit.block.Sign;
import org.bukkit.block.sign.Side;
import org.bukkit.block.sign.SignSide;
import org.bukkit.event.EventHandler;
import org.bukkit.event.EventPriority;
import org.bukkit.event.Listener;
import org.bukkit.event.block.SignChangeEvent;
import org.bukkit.event.player.PlayerEditBookEvent;
import org.bukkit.inventory.meta.BookMeta;

/**
 * Converts emoji inside sign lines and book pages, next to chat.
 *
 * <p>Only the plain string API is used for the text itself: it exists on every
 * Spigot version this plugin targets. The sign dye is touched through the 1.20
 * sign API and guarded by a reflective try/catch, so an older server simply
 * keeps the default black instead of throwing.
 */
public final class SpigotContentListener implements Listener {

    /** Invisible advance declared by the pack's own {@code space} provider. */
    private static final String SPACER = "\uef01";

    private final EmojiTextProcessor processor;

    public SpigotContentListener(EmojiTextProcessor processor) {
        this.processor = processor;
    }

    static boolean hasPua(String text) {
        if (text == null) {
            return false;
        }
        for (int i = 0; i < text.length(); ) {
            int codePoint = text.codePointAt(i);
            i += Character.charCount(codePoint);
            if (codePoint >= 0xE000 && codePoint <= 0xEEFD) {
                return true;
            }
        }
        return false;
    }

    /** Adds one pixel of advance wherever a glyph run meets ordinary text. */
    static String spacing(String text) {
        if (text == null || text.isEmpty()) {
            return text;
        }
        StringBuilder out = new StringBuilder(text.length() + 8);
        boolean afterGlyph = false;
        for (int i = 0; i < text.length(); ) {
            int codePoint = text.codePointAt(i);
            i += Character.charCount(codePoint);
            boolean glyph = codePoint >= 0xE000 && codePoint <= 0xEEFD;
            if (!glyph && afterGlyph) {
                out.append(SPACER);
                afterGlyph = false;
            }
            out.appendCodePoint(codePoint);
            afterGlyph = glyph;
        }
        return out.toString();
    }

    @EventHandler(priority = EventPriority.HIGH, ignoreCancelled = true)
    public void onSignChange(SignChangeEvent event) {
        boolean touched = false;
        for (int i = 0; i < event.getLines().length; i++) {
            String line = event.getLine(i);
            if (line == null || line.isEmpty()) {
                continue;
            }
            EmojiTextProcessor.Result result = processor.process(line);
            if (result.changed() || hasPua(result.text())) {
                event.setLine(i, spacing(result.text()));
                touched = true;
            }
        }
        if (touched) {
            dyeWhite(event.getBlock());
        }
    }

    private void dyeWhite(Block block) {
        try {
            if (!(block.getState() instanceof Sign sign)) {
                return;
            }
            SignSide painted = sign.getSide(Side.FRONT);
            if (painted.getColor() != DyeColor.WHITE) {
                painted.setColor(DyeColor.WHITE);
                sign.update(false);
            }
        } catch (Throwable olderApi) {
            // 1.19 and below have no sign dye API; black text is the default there.
        }
    }

    @EventHandler(priority = EventPriority.HIGH, ignoreCancelled = true)
    public void onBookEdit(PlayerEditBookEvent event) {
        BookMeta meta = (BookMeta) event.getNewBookMeta().clone();
        List<String> pages = meta.getPages();
        List<String> converted = new ArrayList<>(pages.size());
        boolean changed = false;
        for (String page : pages) {
            EmojiTextProcessor.Result result = processor.process(page);
            changed |= result.changed() || hasPua(result.text());
            converted.add(spacing(result.text()));
        }
        if (changed) {
            try {
                meta.setPages(converted);
                event.setNewBookMeta(meta);
            } catch (IllegalArgumentException alreadySigned) {
                // pages are frozen once the book is signed on some versions
                org.bukkit.Bukkit.getLogger().warning(
                        "[UniversalEmoji] could not rewrite signed pages: "
                                + alreadySigned.getMessage());
            }
        }
    }
}
