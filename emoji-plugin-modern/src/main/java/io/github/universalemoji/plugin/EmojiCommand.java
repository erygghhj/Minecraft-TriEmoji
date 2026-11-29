package io.github.universalemoji.plugin;

import org.bukkit.command.Command;
import org.bukkit.command.CommandSender;
import org.bukkit.command.TabExecutor;

import java.util.ArrayList;
import java.util.List;

/**
 * {@code /ue reload | /ue pack | /ue status}.
 *
 * <p>Exists so a resource pack swap does not need a server restart: after
 * editing {@code config.yml} an operator reloads the config and re-pushes the
 * pack to everyone already online. The client still has to download the new
 * zip, but nobody gets kicked and the world stays loaded.
 */
public final class EmojiCommand implements TabExecutor {

    private final UniversalEmojiPlugin plugin;
    private final ResourcePackPusher pusher;

    public EmojiCommand(UniversalEmojiPlugin plugin, ResourcePackPusher pusher) {
        this.plugin = plugin;
        this.pusher = pusher;
    }

    @Override
    public boolean onCommand(CommandSender sender, Command command, String label, String[] args) {
        if (!sender.hasPermission("universalemoji.admin")) {
            sender.sendMessage("[UniversalEmoji] no permission");
            return true;
        }

        String sub = args.length == 0 ? "status" : args[0].toLowerCase();
        switch (sub) {
            case "reload":
                plugin.reloadConfig();
                pusher.pushAll();
                sender.sendMessage("[UniversalEmoji] config reloaded, pack re-pushed to "
                        + plugin.getServer().getOnlinePlayers().size() + " player(s)");
                return true;
            case "pack":
                pusher.pushAll();
                sender.sendMessage("[UniversalEmoji] pack re-pushed to "
                        + plugin.getServer().getOnlinePlayers().size() + " player(s)");
                return true;
            case "status":
                String url = plugin.getConfig().getString("resourcepack.url", "");
                String sha1 = plugin.getConfig().getString("resourcepack.sha1", "");
                sender.sendMessage("[UniversalEmoji] url=" + url);
                sender.sendMessage("[UniversalEmoji] sha1=" + sha1);
                sender.sendMessage("[UniversalEmoji] force="
                        + plugin.getConfig().getBoolean("resourcepack.force", true));
                return true;
            default:
                sender.sendMessage("[UniversalEmoji] usage: /ue status | /ue reload | /ue pack");
                return true;
        }
    }

    @Override
    public List<String> onTabComplete(CommandSender sender, Command command, String alias, String[] args) {
        if (args.length != 1) {
            return List.of();
        }
        List<String> out = new ArrayList<>();
        for (String option : new String[]{"status", "reload", "pack"}) {
            if (option.startsWith(args[0].toLowerCase())) {
                out.add(option);
            }
        }
        return out;
    }
}
