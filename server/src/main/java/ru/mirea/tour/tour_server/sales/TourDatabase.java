package ru.mirea.tour.tour_server.sales;

import java.sql.*;
import java.util.*;

final class TourDatabase {
    interface Work<T> { T run(Connection db) throws SQLException; }
    interface Row<T> { T read(ResultSet row) throws SQLException; }

    static <T> T transaction(Work<T> work) throws SQLException {
        var env = System.getenv();
        String url = env.getOrDefault("TOUR_DB_URL", "jdbc:postgresql://127.0.0.1:5432/tour_stage4_utf8");
        try (Connection db = DriverManager.getConnection(url, env.getOrDefault("TOUR_DB_USER","postgres"),
                env.getOrDefault("TOUR_DB_PASSWORD",""))) {
            db.setAutoCommit(false);
            try {
                T result = work.run(db);
                db.commit();
                return result;
            } catch (SQLException | RuntimeException error) {
                db.rollback();
                throw error;
            }
        }
    }

    private static PreparedStatement prepare(Connection db, String sql, Object... args) throws SQLException {
        PreparedStatement statement = db.prepareStatement(sql);
        for (int i=0; i<args.length; i++) statement.setObject(i+1,args[i]);
        return statement;
    }
    static int update(Connection db, String sql, Object... args) throws SQLException {
        try (var statement=prepare(db,sql,args)) { return statement.executeUpdate(); }
    }
    static <T> List<T> rows(Connection db, String sql, Row<T> fn, Object... args) throws SQLException {
        try (var statement=prepare(db,sql,args); var result=statement.executeQuery()) {
            List<T> values=new ArrayList<>();
            while (result.next()) values.add(fn.read(result));
            return values;
        }
    }
    private TourDatabase() {}
}
