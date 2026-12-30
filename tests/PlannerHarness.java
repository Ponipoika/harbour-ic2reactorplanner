import Ic2ExpReactorPlanner.*;
import Ic2ExpReactorPlanner.components.*;

public class PlannerHarness {
    public static void main(String[] args) {
        if (args.length == 0) return;
        if (args[0].equals("encode")) {
            Reactor r = new Reactor();
            r.clearGrid();
            // args[1] = cells: x,y,id[,heat];x,y,id[,heat]
            String[] cells = args[1].split(";");
            if (!args[1].isEmpty()) {
                for (String c : cells) {
                    String[] p = c.split(",");
                    int x = Integer.parseInt(p[0]);
                    int y = Integer.parseInt(p[1]);
                    int id = Integer.parseInt(p[2]);
                    ReactorItem item = ComponentFactory.createComponent(id);
                    r.setComponentAt(y, x, item);
                    if (p.length > 3) {
                        int h = Integer.parseInt(p[3]);
                        if (h > 0) item.setInitialHeat(h);
                    }
                    if (p.length > 4 && Integer.parseInt(p[4]) != 0) {
                        item.setAutomationThreshold(Integer.parseInt(p[4]));
                    }
                    if (p.length > 5 && Integer.parseInt(p[5]) != 0) {
                        item.setReactorPause(Integer.parseInt(p[5]));
                    }
                }
            }
            r.setCurrentHeat(Double.parseDouble(args[2]));
            r.setFluid(Boolean.parseBoolean(args[3]));
            boolean pulsed = Boolean.parseBoolean(args[4]);
            boolean automated = Boolean.parseBoolean(args[5]);
            boolean injectors = Boolean.parseBoolean(args[6]);
            r.setUsingReactorCoolantInjectors(injectors);
            r.setPulsed(pulsed);
            r.setAutomated(automated);
            if (pulsed) {
                r.setOnPulse(Integer.parseInt(args[7]));
                r.setOffPulse(Integer.parseInt(args[8]));
                r.setSuspendTemp(Integer.parseInt(args[9]));
                r.setResumeTemp(Integer.parseInt(args[10]));
            }
            if (args.length > 11) r.setMaxSimulationTicks(Integer.parseInt(args[11]));
            System.out.println(r.getCode());
            System.out.println(r.getOldCode());
        } else if (args[0].equals("decode")) {
            Reactor r = new Reactor();
            r.clearGrid();
            r.setCode(args[1]);
            StringBuilder sb = new StringBuilder();
            sb.append("fluid=").append(r.isFluid())
              .append(" pulsed=").append(r.isPulsed())
              .append(" automated=").append(r.isAutomated())
              .append(" injectors=").append(r.isUsingReactorCoolantInjectors())
              .append(" heat=").append((int)r.getCurrentHeat())
              .append(" on=").append(r.getOnPulse())
              .append(" off=").append(r.getOffPulse())
              .append(" suspend=").append(r.getSuspendTemp())
              .append(" resume=").append(r.getResumeTemp())
              .append(" maxTicks=").append(r.getMaxSimulationTicks())
              .append("\n");
            for (int y = 0; y < 6; y++) {
                for (int x = 0; x < 9; x++) {
                    ReactorItem it = r.getComponentAt(y, x);
                    if (it == null) continue;
                    sb.append(x).append(",").append(y).append(":").append(it.id)
                      .append(":h=").append((int)it.getInitialHeat())
                      .append(":a=").append(it.getAutomationThreshold())
                      .append(":p=").append(it.getReactorPause())
                      .append(";");
                }
            }
            sb.append("\n");
            System.out.print(sb.toString());
        }
    }
}
