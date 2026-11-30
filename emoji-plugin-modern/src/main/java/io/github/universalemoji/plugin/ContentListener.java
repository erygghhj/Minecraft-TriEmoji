package io.github.universalemoji.plugin;

import io.github.universalemoji.core.EmojiTextProcessor;
import java.util.ArrayList;
import java.util.List;
import net.kyori.adventure.text.Component;
import net.kyori.adventure.text.format.NamedTextColor;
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
 * <p>Two constraints shape this class:
 *
 * <ol>
 *   <li>The client multiplies the glyph colour by the text colour. Signs default
 *       to black text and book pages are always black, so a black tint erases the
 *       coloured emoji completely. Every converted glyph is therefore wrapped in
 *       its own {@link NamedTextColor#WHITE} span: white keeps the original pixels,
 *       while the surrounding text stays black.</li>
 *   <li>The signing step re-sends the client's own copy of the pages, which still
 *       holds the raw emoji, so that pass has to be converted too.</li>
 * </ol>
 */
public final class ContentListener implements Listener {

    private final UniversalEmojiPlugin plugin;
    private final EmojiTextProcessor processor;

    public ContentListener(UniversalEmojiPlugin plugin, EmojiTextProcessor processor) {
        this.plugin = plugin;
        this.processor = processor;
    }

    /** True when the text already carries emoji glyphs, whatever the source. */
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

    /** Invisible spacing glyph declared by the pack's own {@code space} provider. */
    private static final String SPACER = "\uef01";

    /** Wraps every PUA run in a white span so the text colour stops tinting it. */
    static Component withUntintedGlyphs(String text) {
        if (text == null || text.isEmpty()) {
            return Component.empty();
        }
        // One span per run, not per character: a wall of signs holds thousands of
        // these, and every extra component is re-laid out by the client each frame.
        Component out = Component.empty();
        StringBuilder plain = new StringBuilder();
        StringBuilder glyphs = new StringBuilder();
        for (int i = 0; i < text.length(); ) {
            int codePoint = text.codePointAt(i);
            i += Character.charCount(codePoint);
            if (codePoint >= 0xE000 && codePoint <= 0xEEFD) {
                if (plain.length() > 0) {
                    // 2px of advance on both sides of the boundary, so a run never
                    // touches neighbouring text. Runs of glyphs stay tight inside.
                    out = out.append(Component.text(plain + SPACER, NamedTextColor.BLACK));
                    plain.setLength(0);
                }
                glyphs.appendCodePoint(codePoint);
            } else {
                if (glyphs.length() > 0) {
                    out = out.append(Component.text(glyphs + SPACER, NamedTextColor.WHITE));
                    glyphs.setLength(0);
                }
                plain.appendCodePoint(codePoint);
            }
        }
        if (glyphs.length() > 0) {
            out = out.append(Component.text(glyphs.toString(), NamedTextColor.WHITE));
        }
        if (plain.length() > 0) {
            out = out.append(Component.text(plain.toString(), NamedTextColor.BLACK));
        }
        return out;
    }

    /** True when the text is nothing but emoji glyphs and whitespace. */
    static boolean emojiOnly(String text) {
        if (text == null) {
            return false;
        }
        for (int i = 0; i < text.length(); ) {
            int codePoint = text.codePointAt(i);
            i += Character.charCount(codePoint);
            if (codePoint >= 0xE000 && codePoint <= 0xEEFD) {
                continue;
            }
            if (Character.isWhitespace(codePoint)) {
                continue;
            }
            return false;
        }
        return true;
    }

    @EventHandler(priority = EventPriority.HIGH, ignoreCancelled = true)
    public void onSignChange(SignChangeEvent event) {
        boolean touched = false;
        boolean onlyGlyphs = true;
        for (int i = 0; i < event.getLines().length; i++) {
            String line = event.getLine(i);
            if (line == null || line.isEmpty()) {
                continue;
            }
            EmojiTextProcessor.Result result = processor.process(line);
            if (result.changed() || hasPua(result.text())) {
                event.line(i, withUntintedGlyphs(result.text()));
                touched = true;
                onlyGlyphs &= emojiOnly(result.text());
            }
        }
        if (touched) {
            // One line per sign, not per row: a wall of signs would otherwise flood
            // the log with hundreds of entries and stall the write queue.
            plugin.getLogger().info("[sign] converted for " + event.getPlayer().getName());
            Block block = event.getBlock();
            Side side = event.getSide();
            // Colour is a property of the whole sign, never of a single span: the
            // client tints every glyph with it. White is the only value that leaves
            // the bitmap pixels alone, so a sign carrying glyphs gets dyed white.
            plugin.getServer().getScheduler().runTask(plugin, () -> dyeWhite(block, side));
        }
    }

    private void dyeWhite(Block block, Side side) {
        if (!(block.getState() instanceof Sign sign)) {
            return;
        }
        SignSide painted = sign.getSide(side);
        if (painted.getColor() != DyeColor.WHITE) {
            painted.setColor(DyeColor.WHITE);
            // No physics: a wall of signs must not cascade block updates.
            sign.update(false);
        }
    }

    @EventHandler(priority = EventPriority.HIGH, ignoreCancelled = true)
    public void onBookEdit(PlayerEditBookEvent event) {
        // The signing step re-sends the client's own copy of the pages, which still
        // holds the raw emoji: skipping it here leaves the finished book unconverted.
        BookMeta meta = (BookMeta) event.getNewBookMeta().clone();
        List<String> pages = meta.getPages();
        List<Component> converted = new ArrayList<>(pages.size());
        boolean changed = false;
        for (String page : pages) {
            EmojiTextProcessor.Result result = processor.process(page);
            changed |= result.changed() || hasPua(result.text());
            converted.add(withUntintedGlyphs(result.text()));
        }
        if (changed) {
            try {
                meta.pages(converted);
                event.setNewBookMeta(meta);
                plugin.getLogger().info("[book] converted page(s) for "
                        + event.getPlayer().getName() + " (signing=" + event.isSigning() + ")");
            } catch (IllegalArgumentException alreadySigned) {
                plugin.getLogger().warning("[book] could not rewrite pages while signing: "
                        + alreadySigned.getMessage());
            }
        }
    }
}
