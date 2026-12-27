package __PACKAGE__;

import net.fabricmc.api.ModInitializer;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

/**
 * Entry point of __MOD_NAME__.
 *
 * <p>Keep client-only imports (rendering, key bindings, screens) out of this class so the mod
 * still loads on a dedicated server. Register items, blocks, commands and events from
 * {@link #onInitialize()}.</p>
 */
public final class __MAIN_CLASS__ implements ModInitializer {
    /** Mod id, also used as the registry namespace, e.g. {@code __MOD_ID__:example_item}. */
    public static final String MOD_ID = "__MOD_ID__";

    /** Shared logger. */
    public static final Logger LOGGER = LoggerFactory.getLogger(MOD_ID);

    @Override
    public void onInitialize() {
        LOGGER.info("Hello from {}!", MOD_ID);
    }
}
