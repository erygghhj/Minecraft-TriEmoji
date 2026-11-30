package io.github.universalemoji.plugin;

import io.github.universalemoji.core.EmojiTextProcessor;
import java.util.ArrayList;
import java.util.List;
import net.kyori.adventure.text.Component;
import net.kyori.adventure.text.format.NamedTextColor;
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
            if (codePoint >= 0xE000 && codePoint <= 0xF8FF) {
                return true;
            }
        }
        return false;
    }

    /** Wraps every PUA run in a white span so the text colour stops tinting it. */
    static Component withUntintedGlyphs(String text) {
        if (text == null || text.isEmpty()) {
            return Component.empty();
        }
        Component out = Component.empty();
        StringBuilder plain = new StringBuilder();
        for (int i = 0; i < text.length(); ) {
            int codePoint = text.codePointAt(i);
            i += Character.charCount(codePoint);
            if (codePoint >= 0xE000 && codePoint <= 0xF8FF) {
                if (plain.length() > 0) {
                    out = out.append(Component.text(plain.toString(), NamedTextColor.BLACK));
                    plain.setLength(0);
                }
                out = out.append(Component.text(String.valueOf((char) codePoint), NamedTextColor.WHITE));
            } else {
                plain.appendCodePoint(codePoint);
            }
        }
        if (plain.length() > 0) {
            out = out.append(Component.text(plain.toString(), NamedTextColor.BLACK));
        }
        return out;
    }

    @EventHandler(priority = EventPriority.HIGH, ignoreCancelled = true)
    public void onSignChange(SignChangeEvent event) {
        for (int i = 0; i < event.getLines().length; i++) {
            String line = event.getLine(i);
            if (line == null || line.isEmpty()) {
                continue;
            }
            EmojiTextProcessor.Result result = processor.process(line);
            if (result.changed() || hasPua(result.text())) {
                event.line(i, withUntintedGlyphs(result.text()));
                plugin.getLogger().info("[sign] converted line " + i + " for "
                        + event.getPlayer().getName());
            }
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
