package io.github.judacio500.yahplatform.client.network;

import java.nio.file.Files;
import java.nio.file.Path;

/** Preserve development overrides; resolve the installed app relative to its JAR. */
final class ClientSettings
{
    private ClientSettings() {}

    private static Path home()
    {
        try
        {
            Path jar = Path.of(ClientSettings.class.getProtectionDomain().getCodeSource().getLocation().toURI());
            Path app = jar.getParent();
            if(Files.isRegularFile(jar) && app != null && "app".equals(app.getFileName().toString()))
            {
                Path root = app.getParent();
                if(root != null && Files.isDirectory(root.resolve("runtime"))) return root;
            }
        }
        catch(Exception ignored) {}
        return Path.of("").toAbsolutePath().normalize();
    }

    static String truststore()
    {
        String override = System.getenv("YAH_TLS_TRUSTSTORE");
        return override == null || override.isBlank() ? home().resolve("config/truststore.jks").toString() : override;
    }

    static String truststorePassword()
    {
        String override = System.getenv("YAH_TLS_TRUSTSTORE_PASSWORD");
        return override == null || override.isBlank() ? "changeit" : override;
    }

    static Path packagesRoot() { return home().resolve("packages"); }
}
