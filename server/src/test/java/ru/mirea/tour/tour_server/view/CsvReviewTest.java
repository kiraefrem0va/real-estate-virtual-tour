package ru.mirea.tour.tour_server.view;

import java.util.*;
import org.junit.jupiter.api.Test;
import ru.mirea.tour.tour_server.view.data.*;
import ru.mirea.tour.tour_server.view.registration.*;
import ru.mirea.tour.tour_server.procedural.ViewSummaryProcedural;
import static org.junit.jupiter.api.Assertions.*;

class CsvReviewTest {
    private final EventLog log = new EventLog();
    private final EventRegistrar registrar = EventRegistrar.withDefaultRules(ViewSummaryApp.sampleCatalog(), log);
    private final EventCsvReader csv = new EventCsvReader();

    @Test void rejectsSixthFieldAndContinues() {
        var result = registrar.register(csv.parse(List.of("S1;0;ENTER_ROOM;hall;;extra", "S1;0;ENTER_ROOM;hall;")));
        assertEquals(1, result.accepted());
        assertEquals(1, log.size());
        assertTrue(result.errors().get(0).contains("лишнее поле CSV"));
    }

    @Test void reportsPhysicalLineInBothVersions() {
        var lines = List.of("# комментарий", " ", "S1;0;ENTER_ROOM;hall;;extra");
        var result = registrar.register(csv.parse(lines));
        var errors = new ArrayList<String>();
        int count = ViewSummaryProcedural.registerEvents(ViewSummaryProcedural.parseEvents(lines),
                Map.of("S1","K-12"), Map.of("hall","K-12"), Map.of(), new ArrayList<>(), errors);
        assertEquals(0, count);
        assertEquals(result.errors(), errors);
        assertEquals("Событие 1 отклонено: лишнее поле CSV (строка 3)", errors.get(0));
    }
}
