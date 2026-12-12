"""Configuration for the real local platform or the isolated legacy test database."""
import os
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

from dotenv import load_dotenv
from psycopg.conninfo import conninfo_to_dict

BASE_DIR = Path(__file__).resolve().parent.parent
load_dotenv(BASE_DIR / ".env", override=False)


def _local_panel_profile():
    # The generated panel.env is the single source of truth for Docker.
    # Do not mix one of its credentials with an unrelated legacy .env.
    dsn = os.getenv("YAH_PG_ADMIN_DSN", "")
    uri = os.getenv("YAH_MONGO_ADMIN_URI", "")
    if not dsn and not uri:
        return None, None
    if not dsn or not uri:
        raise RuntimeError("Load both YAH admin credentials from panel.env.")
    docker_local = os.getenv("YAH_DOCKER_LOCAL") == "1"
    pg_hosts = ("postgres",) if docker_local else ("127.0.0.1", "localhost", "::1")
    mongo_hosts = ("mongo",) if docker_local else ("127.0.0.1", "localhost", "::1")
    try:
        pg = conninfo_to_dict(dsn)
        mongo = urlsplit(uri)
        if (set(pg) - {"host", "port", "dbname", "user", "password", "sslmode"}
            or pg.get("host") not in pg_hosts
            or pg.get("dbname") != "yah_platform" or pg.get("user") != "yah_admin"
            or not pg.get("password") or not 1 <= int(pg["port"]) <= 65535
            or pg.get("sslmode", "disable") not in ("disable", "prefer", "require", "verify-ca", "verify-full")
            or mongo.scheme != "mongodb" or mongo.hostname not in mongo_hosts
            or not mongo.port or mongo.username != "yah_admin" or not mongo.password
            or mongo.path != "/yah_platform"
            or parse_qs(mongo.query).get("authSource") != ["yah_platform"]
            or (docker_local and (int(pg["port"]) != 5432 or mongo.port != 27017
                                  or pg.get("sslmode") != "disable"))):
            raise ValueError("Invalid local profile")
        return pg, uri
    except Exception:
        # Driver/parser exceptions may include a credential or URI.
        raise RuntimeError("Invalid local panel.env profile; check generated configuration.") from None


_LOCAL_PG, _LOCAL_MONGO = _local_panel_profile()


class PostgreSQLConfig:
    HOST = _LOCAL_PG["host"] if _LOCAL_PG else os.getenv("POSTGRES_HOST", "127.0.0.1")
    PORT = int(_LOCAL_PG["port"] if _LOCAL_PG else os.getenv("POSTGRES_PORT", "5433"))
    DATABASE = _LOCAL_PG["dbname"] if _LOCAL_PG else os.getenv("POSTGRES_DB", "yah_platform")
    USER = _LOCAL_PG["user"] if _LOCAL_PG else os.getenv("POSTGRES_USER", "yah_admin")
    PASSWORD = _LOCAL_PG["password"] if _LOCAL_PG else os.getenv("POSTGRES_PASSWORD", "")
    SCHEMA = "public" if _LOCAL_PG else os.getenv("POSTGRES_SCHEMA", "public")
    SSLMODE = _LOCAL_PG.get("sslmode", "disable") if _LOCAL_PG else os.getenv("POSTGRES_SSLMODE", "verify-full")
    TIMEOUT = 5

    @classmethod
    def esta_configurado(cls):
        # Only allow the two known schema layouts. This is also the SQL search_path allowlist.
        schema_ok = ((cls.DATABASE == "yah_platform" and cls.SCHEMA == "public")
                     or (cls.DATABASE == "yah_platform_test" and cls.SCHEMA == "yah"
                         and cls.USER == "yah_test_admin" and cls.HOST in ("127.0.0.1", "localhost", "::1")))
        ssl_ok = (cls.SSLMODE in ("disable", "allow", "prefer", "require", "verify-ca", "verify-full")
                  and (cls.HOST in ("127.0.0.1", "localhost", "::1") or cls.SSLMODE == "verify-full"
                       or (_LOCAL_PG is not None and os.getenv("YAH_DOCKER_LOCAL") == "1"
                           and cls.HOST == "postgres" and cls.SSLMODE == "disable")))
        return bool(cls.HOST and 1 <= cls.PORT <= 65535 and cls.DATABASE and cls.USER
                    and cls.PASSWORD and schema_ok and ssl_ok)


class MongoDBConfig:
    URI = _LOCAL_MONGO if _LOCAL_MONGO else os.getenv("MONGO_URI", "")
    DATABASE = "yah_platform" if _LOCAL_MONGO else os.getenv("MONGO_DB", "yah_platform")
    TIMEOUT = 5000

    @classmethod
    def esta_configurado(cls):
        return bool(cls.URI and cls.DATABASE == PostgreSQLConfig.DATABASE
                    and cls.DATABASE in ("yah_platform", "yah_platform_test")
                    and cls.URI.startswith(("mongodb://", "mongodb+srv://")))


class AppConfig:
    ENVIRONMENT = os.getenv("APP_ENV", "development")
