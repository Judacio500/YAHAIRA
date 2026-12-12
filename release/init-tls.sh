#!/bin/sh
set -eu
umask 077
private=/tls-private/server.jks
public=/tls-public/truststore.jks
cert=/tls-public/server.cer
if [ ! -s "$private" ]; then
    if [ -e "$private" ]; then echo 'Empty private keystore; refusing replacement' >&2; exit 1; fi
    keytool -genkeypair -alias yah-local -keyalg RSA -keysize 3072 -validity 365 -dname 'CN=localhost' \
      -ext 'SAN=dns:localhost,ip:127.0.0.1' -storetype JKS -keystore "$private" \
      -storepass:env YAH_TLS_PASSWORD -keypass:env YAH_TLS_PASSWORD
fi
keytool -list -alias yah-local -keystore "$private" -storetype JKS -storepass:env YAH_TLS_PASSWORD >/dev/null
# Export the matching public certificate. Never copy the private JKS to the client.
keytool -exportcert -alias yah-local -keystore "$private" -storetype JKS -storepass:env YAH_TLS_PASSWORD -file "$cert.tmp"
rm -f "$public.tmp"
keytool -importcert -noprompt -alias yah-local -storetype JKS -file "$cert.tmp" -keystore "$public.tmp" -storepass changeit
mv "$cert.tmp" "$cert"
mv "$public.tmp" "$public"
# Private file readable by the unprivileged server UID in Linux; public store is not a secret.
chown 10001:10001 "$private" 2>/dev/null || true
chmod 600 "$private"
chmod 644 "$public" "$cert"
