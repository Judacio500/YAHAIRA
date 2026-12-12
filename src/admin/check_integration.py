"""Read-only checks for the live admin profile; optional SQL CRUD is rolled back."""
import argparse
import sys
from uuid import uuid4

from database.config import PostgreSQLConfig as PG, MongoDBConfig as MG
from database.postgresql import obtener_conexion, ejecutar_consulta
from database.mongodb import obtener_base_datos
from services.seguridad import generar_hash
from services.usuarios import listar_usuarios
from services.videojuegos import listar_videojuegos
from services.versiones import listar_versiones
from services.mundos import listar_mundos
from queries.partidas import listar_partidas, listar_salas
from queries.consultas_sql import ranking_jugadores
from queries.consultas_mongo import eventos_por_tipo, snapshots_por_sala


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def check_sql():
    require(PG.esta_configurado(), "PostgreSQL configuration is incomplete")
    identity = ejecutar_consulta("SELECT current_database() AS db, current_user AS role, current_schema() AS schema")[0]
    require((identity["db"], identity["role"], identity["schema"]) == ("yah_platform", "yah_admin", "public"), "Unexpected SQL destination")
    for table, column in (("users", "user_id"), ("games", "game_id"), ("game_versions", "game_id"),
                          ("sessions", "session_id"), ("rooms", "room_id"), ("matches", "match_id"),
                          ("match_players", "match_id")):
        # Identifiers are fixed constants, not external input.
        ejecutar_consulta(f"SELECT {column} FROM {table} LIMIT 1")
    grants = ejecutar_consulta("""SELECT has_table_privilege(current_user, 'public.users', 'DELETE') AS deletion,
        has_column_privilege(current_user, 'public.users', 'password_hash', 'SELECT') AS read_hash""")[0]
    require(grants["deletion"] and not grants["read_hash"], "Expected admin permission migration is missing or role is overprivileged")
    listar_usuarios()
    listar_videojuegos()
    listar_versiones()
    listar_partidas()
    listar_salas()
    ranking_jugadores()
    print("SQL schema, permissions, CRUD reads and ranking: OK")


def check_mongo():
    require(MG.esta_configurado(), "MongoDB configuration is incomplete")
    with obtener_base_datos() as db:
        require(db.name == "yah_platform", "Unexpected MongoDB destination")
        users = db.command("connectionStatus")["authInfo"]["authenticatedUsers"]
        require({"user": "yah_admin", "db": "yah_platform"} in users, "Unexpected MongoDB role")
        for collection in ("worlds", "snapshots", "game_events", "telemetry"):
            db[collection].find_one({}, {"_id": 1})
    listar_mundos()
    eventos_por_tipo()
    snapshots_por_sala()
    print("MongoDB identity, collection reads and aggregations: OK")


def check_sql_crud():
    user_id = uuid4()
    username = "smoke_" + user_id.hex[:24]
    digest = generar_hash(uuid4().hex)
    # No commit, even if a statement fails. Existing data is never selected for mutation.
    conn = obtener_conexion()
    try:
        with conn.cursor() as cursor:
            cursor.execute("INSERT INTO users(user_id,username,password_hash,role,active) VALUES(%s,%s,%s,'player',true)", (user_id, username, digest))
            require(cursor.rowcount == 1, "SQL insert failed")
            cursor.execute("UPDATE users SET active=false WHERE user_id=%s", (user_id,))
            require(cursor.rowcount == 1, "SQL update failed")
            cursor.execute("SELECT active FROM users WHERE user_id=%s", (user_id,))
            require(cursor.fetchone()["active"] is False, "SQL read after update failed")
            cursor.execute("DELETE FROM users WHERE user_id=%s", (user_id,))
            require(cursor.rowcount == 1, "SQL delete failed")
    finally:
        try:
            conn.rollback()
        finally:
            conn.close()
    print("SQL user CRUD: OK (rolled back)")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--sql-crud", action="store_true", help="also verify user writes in one rolled-back transaction")
    args = parser.parse_args()
    try:
        check_sql()
        check_mongo()
        if args.sql_crud:
            check_sql_crud()
    except Exception as exc:
        # Do not print driver errors/DSNs or documents.
        print("Admin integration check failed: " + type(exc).__name__, file=sys.stderr)
        return 1
    print("ADMIN_INTEGRATION_OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
