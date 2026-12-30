import java.lang.reflect.*;
public class V3Harness {
    public static void main(String[] a) throws Exception {
        Class<?> cls = Class.forName("uk.co.talonius.ic2.URLEncoder");
        Constructor<?> ctor = cls.getDeclaredConstructor(); ctor.setAccessible(true);
        Object enc = ctor.newInstance();
        Method write = cls.getDeclaredMethod("writeInteger", int.class, int.class); write.setAccessible(true);
        write.invoke(enc, Integer.parseInt(a[0]), 16); // timing
        write.invoke(enc, Integer.parseInt(a[1]), 3);  // chambers
        int[][] grid = new int[9][6];
        // args: list of x,y,v3id;... optional third component from args[3]? we pass encoded as args[2]
        if (a.length > 2 && !a[2].isEmpty()) {
            for (String c : a[2].split(";")) {
                if (c.isEmpty()) continue;
                String[] p = c.split(",");
                grid[Integer.parseInt(p[0])][Integer.parseInt(p[1])] = Integer.parseInt(p[2]);
            }
        }
        for (int x = 0; x < 9; ++x)
            for (int y = 0; y < 6; ++y)
                write.invoke(enc, grid[x][y], 7);
        write.invoke(enc, Integer.parseInt(a[3]), 10); // initial heat units
        Method get = cls.getDeclaredMethod("getDataCode"); get.setAccessible(true);
        System.out.println(get.invoke(enc));
    }
}
