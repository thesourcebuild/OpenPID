% Mirrors examples-gnuplot/relay_output.c: same Kp/Ki/Kd, time-proportioning
% window, and minimum relay dwell time, driving a simulated
% heater/temperature plant in place of a real relay and sensor.
%
% Run from this directory (or add it to the MATLAB path first):
%   >> relay_output

TICK_MS = 50;
SAMPLE_MS = 100;
WINDOW_MS = 5000;
NUM_TICKS = 600; % 30 simulated seconds

% Minimum time the relay must hold a state before it's allowed to switch
% again. Real relays/SSRs can't toggle arbitrarily fast anyway; this also
% keeps the simulation from chattering during the low-duty startup
% transient, when the PID output sits right at the "elapsed < Output"
% crossover and would otherwise flip several times within a few hundred ms.
% Set to 0 to disable and see the raw (chattering) relay behavior.
MIN_DWELL_MS = 200;

Kp = 2; Ki = 5; Kd = 1;
pid = pid_controller(Kp, Ki, Kd, SAMPLE_MS / 1000, 0, WINDOW_MS);
pid.set_mode(1, 0);

Setpoint = 100;
Input = 20; % starting temperature
Output = 0;

windowStartMs = 0;
sampleAccumMs = 0;
simTimeMs = 0;
relay_on = 0;
lastSwitchMs = -MIN_DWELL_MS; % so the very first switch isn't blocked

% toy thermal plant: the heater adds energy while the relay is on, ambient
% cooling always pulls the temperature back down
heat_gain = 2.0;
cool_loss = 0.01;

t = zeros(NUM_TICKS, 1);
setpoint_h = zeros(NUM_TICKS, 1);
input_h = zeros(NUM_TICKS, 1);
duty_h = zeros(NUM_TICKS, 1);
relay_h = zeros(NUM_TICKS, 1);

for i = 1:NUM_TICKS
    sampleAccumMs = sampleAccumMs + TICK_MS;
    if sampleAccumMs >= SAMPLE_MS
        Output = pid.update(Setpoint, Input);
        sampleAccumMs = 0;
    end

    % turn the output pin on/off based on pid output
    if simTimeMs - windowStartMs > WINDOW_MS % time to shift the Relay Window
        windowStartMs = windowStartMs + WINDOW_MS;
    end

    desired_relay_on = double((simTimeMs - windowStartMs) < Output);
    if desired_relay_on ~= relay_on && (simTimeMs - lastSwitchMs) >= MIN_DWELL_MS
        relay_on = desired_relay_on;
        lastSwitchMs = simTimeMs;
    end

    if relay_on
        heater_power = heat_gain;
    else
        heater_power = 0;
    end
    Input = Input + heater_power - Input * cool_loss;

    simTimeMs = simTimeMs + TICK_MS;

    t(i) = simTimeMs / 1000;
    setpoint_h(i) = Setpoint;
    input_h(i) = Input;
    duty_h(i) = Output / WINDOW_MS * 100; % duty cycle, as a percentage
    relay_h(i) = relay_on * 100;

    if relay_on
        relay_str = 'ON ';
    else
        relay_str = 'OFF';
    end
    fprintf('t=%6.2fs  relay=%s  duty=%5.1f%%  Input=%7.3f\n', t(i), relay_str, duty_h(i), Input);
end

figure('Name', 'PID_RelayOutput');
yyaxis left
plot(t, setpoint_h, 'LineWidth', 2, 'DisplayName', 'Setpoint');
hold on;
plot(t, input_h, 'LineWidth', 2, 'DisplayName', 'Input');
ylabel('temperature');

% Duty cycle and Relay both live on 0-100, which coincides with the
% temperature axis (Setpoint=100, and the x-axis sits at 0) - put them on
% their own right-hand axis so they're not drawn on top of Setpoint/Input.
yyaxis right
plot(t, duty_h, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Duty cycle (%)');
stairs(t, relay_h, 'LineWidth', 1.5, 'Color', [0.84 0.15 0.16], 'DisplayName', 'Relay (on=100)');
ylim([-10 110]);
ylabel('duty / relay (%)');
hold off;

grid on;
xlabel('time (s)');
title('PID Relay Output');
legend('Location', 'eastoutside');
