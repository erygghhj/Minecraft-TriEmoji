package io.github.universalemoji.plugin;

import org.bukkit.event.EventHandler;
import org.bukkit.event.EventPriority;
import org.bukkit.event.Listener;
import org.bukkit.event.player.PlayerResourcePackStatusEvent;

/**
 * Mirrors the client side resource pack verdict into the server log.
 *
 * <p>Without this the server has no idea whether a client actually received
 * the pack: a failed download and a declined prompt both look like "the player
 * joined and typed tofu". Status names are compared as strings so the class
 * still compiles against the older enum layouts.
 */
public final class ResourcePackStatusListener implements Listener {

    private final UniversalEmojiPlugin plugin;

    public ResourcePackStatusListener(UniversalEmojiPlugin plugin) {
        this.plugin = plugin;
    }

    @EventHandler(priority = EventPriority.MONITOR)
    public void onStatus(PlayerResourcePackStatusEvent event) {
        String status = event.getStatus().name();
        String name = event.getPlayer().getName();

        if ("SUCCESSFULLY_LOADED".equals(status)) {
            plugin.getLogger().info("[pack] " + name + " loaded the resource pack");
        } else if ("FAILED_DOWNLOAD".equals(status)) {
            plugin.getLogger().warning("[pack] " + name + " FAILED to download the pack - "
                    + "the url is unreachable from the client network, or the sha1 does not match");
        } else if ("DECLINED".equals(status)) {
            plugin.getLogger().warning("[pack] " + name + " declined the pack prompt");
        } else {
            plugin.getLogger().info("[pack] " + name + " -> " + status);
        }
    }
}
