import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemoryLayout;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.StructLayout;
import java.lang.foreign.SymbolLookup;
import java.lang.invoke.MethodHandle;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.List;
import java.util.SplittableRandom;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_BOOLEAN;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

public class EngineStressTest {

    static final long MID = 5_000;
    static final byte BUY_LIMIT = 0, SELL_LIMIT = 1, BUY_MARKET = 2, SELL_MARKET = 3;
    static final int ORDER_OK = 0;

    static final StructLayout MATCHES_LAYOUT = MemoryLayout.structLayout(
            ADDRESS.withName("matched"), JAVA_INT.withName("count"), JAVA_INT.withName("capacity"));
    static final long MATCH_COUNT_OFFSET =
            MATCHES_LAYOUT.byteOffset(MemoryLayout.PathElement.groupElement("count"));

    static final MethodHandle ORDERBOOK_CREATE, ORDERBOOK_DESTROY, MATCHES_CREATE, MATCHES_DESTROY,
            PLACE_ORDER, PLACE_MARKET_ORDER, BEST_BID;

    static {
        String lib = System.getProperty("engine.lib");
        if (lib == null || lib.isBlank()) {
            throw new IllegalStateException("Pass -Dengine.lib=<path to libengine.dylib/.so> (or use ./stress.sh)");
        }
        Linker linker = Linker.nativeLinker();
        SymbolLookup symbols = SymbolLookup.libraryLookup(Path.of(lib), Arena.global());
        ORDERBOOK_CREATE = bind(linker, symbols, "orderbook_create", FunctionDescriptor.of(ADDRESS));
        ORDERBOOK_DESTROY = bind(linker, symbols, "orderbook_destroy", FunctionDescriptor.ofVoid(ADDRESS));
        MATCHES_CREATE = bind(linker, symbols, "matches_create", FunctionDescriptor.of(ADDRESS));
        MATCHES_DESTROY = bind(linker, symbols, "matches_destroy", FunctionDescriptor.ofVoid(ADDRESS));
        PLACE_ORDER = bind(linker, symbols, "place_order",
                FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_BOOLEAN, JAVA_LONG, JAVA_LONG, ADDRESS, ADDRESS));
        PLACE_MARKET_ORDER = bind(linker, symbols, "place_market_order",
                FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_BOOLEAN, JAVA_LONG, ADDRESS));
        BEST_BID = bind(linker, symbols, "best_bid", FunctionDescriptor.of(JAVA_LONG, ADDRESS));
    }

    static MethodHandle bind(Linker linker, SymbolLookup symbols, String name, FunctionDescriptor fd) {
        return linker.downcallHandle(symbols.find(name).orElseThrow(
                () -> new IllegalStateException("Symbol not found in engine library: " + name)), fd);
    }

    static final class Orders {
        final byte[] type;
        final long[] price;
        final long[] qty;
        int size;

        Orders(int capacity) {
            type = new byte[capacity];
            price = new long[capacity];
            qty = new long[capacity];
        }

        void add(byte t, long p, long q) {
            type[size] = t;
            price[size] = p;
            qty[size] = q;
            size++;
        }
    }

    record Scenario(String name, String description, Orders seed, Orders flow) {}

    record RunResult(long nanos, long orders, long fills, long rejected) {
        double ordersPerSec() { return orders * 1e9 / nanos; }
        double fillsPerSec() { return fills * 1e9 / nanos; }
        double nsPerOrder() { return (double) nanos / orders; }
    }

    static Scenario passiveInserts(int n, long seed) {
        SplittableRandom rnd = new SplittableRandom(seed);
        Orders flow = new Orders(n);
        for (int i = 0; i < n; i++) {
            boolean buy = (i & 1) == 0;
            long offset = 1 + rnd.nextInt(1_000);
            flow.add(buy ? BUY_LIMIT : SELL_LIMIT, buy ? MID - offset : MID + offset, 1 + rnd.nextInt(100));
        }
        return new Scenario("passive-inserts", "100% resting limit orders, no matching", new Orders(0), flow);
    }

    static Scenario mixed(int n, long seed) {
        final int marketPercent = 15;
        final int ownSideReach = 20;
        final int crossingReach = 5;
        SplittableRandom rnd = new SplittableRandom(seed);
        Orders seedBook = depth(ownSideReach, 50, 100);
        Orders flow = new Orders(n);
        for (int i = 0; i < n; i++) {
            boolean buy = rnd.nextBoolean();
            long qty = 1 + rnd.nextInt(100);
            if (rnd.nextInt(100) < marketPercent) {
                flow.add(buy ? BUY_MARKET : SELL_MARKET, 0, qty);
            } else {
                long offset = rnd.nextInt(ownSideReach + crossingReach + 1);
                long price = buy ? MID - ownSideReach + offset : MID + ownSideReach - offset;
                flow.add(buy ? BUY_LIMIT : SELL_LIMIT, price, qty);
            }
        }
        return new Scenario("mixed", "85% limit near touch (many crossing), 15% market", seedBook, flow);
    }

    static Scenario marketSweep(int n, long seed) {
        final int ordersPerSweep = 10;
        final int maxLimitQty = 100;
        final int maxSweepQtyForBalancedBook = (ordersPerSweep - 1) * maxLimitQty;
        final int levels = 100;
        SplittableRandom rnd = new SplittableRandom(seed);
        Orders seedBook = depth(levels, 300, 50);
        Orders flow = new Orders(n);
        for (int i = 0; i < n; i++) {
            boolean buy = rnd.nextBoolean();
            if (i % ordersPerSweep == ordersPerSweep - 1) {
                flow.add(buy ? BUY_MARKET : SELL_MARKET, 0, 1 + rnd.nextInt(maxSweepQtyForBalancedBook));
            } else {
                long offset = 1 + rnd.nextInt(levels);
                flow.add(buy ? BUY_LIMIT : SELL_LIMIT, buy ? MID - offset : MID + offset, 1 + rnd.nextInt(maxLimitQty));
            }
        }
        return new Scenario("market-sweep", "90% resting limit, 10% market sweeping ~9 orders", seedBook, flow);
    }

    static Orders depth(int levels, int ordersPerLevel, long qty) {
        Orders o = new Orders(2 * levels * ordersPerLevel);
        for (int level = 1; level <= levels; level++) {
            for (int k = 0; k < ordersPerLevel; k++) {
                o.add(BUY_LIMIT, MID - level, qty);
                o.add(SELL_LIMIT, MID + level, qty);
            }
        }
        return o;
    }

    static RunResult runOnce(Scenario s) throws Throwable {
        MemorySegment book = (MemorySegment) ORDERBOOK_CREATE.invokeExact();
        MemorySegment matches = ((MemorySegment) MATCHES_CREATE.invokeExact()).reinterpret(MATCHES_LAYOUT.byteSize());
        if (book.equals(MemorySegment.NULL)) throw new OutOfMemoryError("orderbook_create returned NULL");
        try {
            submit(book, matches, s.seed());
            long start = System.nanoTime();
            Counts counts = submit(book, matches, s.flow());
            long nanos = System.nanoTime() - start;
            return new RunResult(nanos, s.flow().size, counts.fills(), counts.rejected());
        } finally {
            ORDERBOOK_DESTROY.invokeExact(book);
            MATCHES_DESTROY.invokeExact(matches);
        }
    }

    record Counts(long fills, long rejected) {}

    static Counts submit(MemorySegment book, MemorySegment matches, Orders o) throws Throwable {
        byte[] type = o.type;
        long[] price = o.price;
        long[] qty = o.qty;
        long fills = 0, rejected = 0;
        for (int i = 0, n = o.size; i < n; i++) {
            byte t = type[i];
            int status = t <= SELL_LIMIT
                    ? (int) PLACE_ORDER.invokeExact(book, t == BUY_LIMIT, price[i], qty[i], matches, MemorySegment.NULL)
                    : (int) PLACE_MARKET_ORDER.invokeExact(book, t == BUY_MARKET, qty[i], matches);
            if (status != ORDER_OK) rejected++;
            fills += takeMatchCount(matches);
        }
        return new Counts(fills, rejected);
    }

    static int takeMatchCount(MemorySegment matches) {
        int count = matches.get(JAVA_INT, MATCH_COUNT_OFFSET);
        matches.set(JAVA_INT, MATCH_COUNT_OFFSET, 0);
        return count;
    }

    static double callOverheadNs(int n) throws Throwable {
        MemorySegment book = (MemorySegment) ORDERBOOK_CREATE.invokeExact();
        try {
            long sink = 0;
            for (int i = 0; i < n; i++) sink += (long) BEST_BID.invokeExact(book);
            long start = System.nanoTime();
            for (int i = 0; i < n; i++) sink += (long) BEST_BID.invokeExact(book);
            long nanos = System.nanoTime() - start;
            if (sink == 42) System.out.print("");
            return (double) nanos / n;
        } finally {
            ORDERBOOK_DESTROY.invokeExact(book);
        }
    }

    public static void main(String[] args) throws Throwable {
        int orders = args.length > 0 ? Integer.parseInt(args[0].replace("_", "")) : 5_000_000;
        int runs = args.length > 1 ? Integer.parseInt(args[1]) : 5;
        int warmups = 3;

        System.out.printf("Order matching engine - max throughput stress test%n");
        System.out.printf("JVM: %s %s | %s/%s | %d cores%n", System.getProperty("java.vm.name"),
                System.getProperty("java.version"), System.getProperty("os.name"), System.getProperty("os.arch"),
                Runtime.getRuntime().availableProcessors());
        System.out.printf("Library: %s%n", System.getProperty("engine.lib"));
        System.out.printf("Orders per run: %,d | warmup runs: %d | measured runs: %d | single thread%n%n",
                orders, warmups, runs);

        List<Scenario> scenarios = List.of(passiveInserts(orders, 1), mixed(orders, 2), marketSweep(orders, 3));

        System.out.printf("FFM downcall overhead (best_bid): %.1f ns/call%n%n", callOverheadNs(orders));

        record Summary(Scenario s, RunResult best, double medianOps, long fills, long rejected) {}
        Summary[] summaries = new Summary[scenarios.size()];

        for (int idx = 0; idx < scenarios.size(); idx++) {
            Scenario s = scenarios.get(idx);
            System.out.printf("== %s: %s%n", s.name(), s.description());
            for (int w = 0; w < warmups; w++) runOnce(s);

            RunResult[] results = new RunResult[runs];
            for (int r = 0; r < runs; r++) {
                results[r] = runOnce(s);
                System.out.printf("   run %d: %,15.0f orders/s  %7.1f ns/order  %,15.0f fills/s%n",
                        r + 1, results[r].ordersPerSec(), results[r].nsPerOrder(), results[r].fillsPerSec());
            }
            RunResult best = Arrays.stream(results).max((a, b) -> Double.compare(a.ordersPerSec(), b.ordersPerSec()))
                    .orElseThrow();
            double[] ops = Arrays.stream(results).mapToDouble(RunResult::ordersPerSec).sorted().toArray();
            summaries[idx] = new Summary(s, best, ops[ops.length / 2], results[0].fills(), results[0].rejected());
            System.out.println();
        }

        System.out.println("== Results (max throughput = best measured run)");
        System.out.printf("%-16s %16s %16s %10s %16s %13s %10s%n",
                "scenario", "max orders/s", "median orders/s", "ns/order", "fills/s @max", "fills/run", "rejected");
        for (Summary sm : summaries) {
            System.out.printf("%-16s %,16.0f %,16.0f %10.1f %,16.0f %,13d %,10d%n",
                    sm.s().name(), sm.best().ordersPerSec(), sm.medianOps(), sm.best().nsPerOrder(),
                    sm.best().fillsPerSec(), sm.fills(), sm.rejected());
        }
        Summary peak = Arrays.stream(summaries)
                .max((a, b) -> Double.compare(a.best().ordersPerSec(), b.best().ordersPerSec())).orElseThrow();
        System.out.printf("%nPeak engine throughput: %,.0f orders/s (%s)%n",
                peak.best().ordersPerSec(), peak.s().name());
    }
}
