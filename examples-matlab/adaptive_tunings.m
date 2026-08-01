% Mirrors examples-gnuplot/adaptive_tunings.c: switches between conservative
% and aggressive tunings based on distance from setpoint, driving a
% simulated first-order plant, using pid_controller.m in place of the C
% library.
%
% Run from this directory (or add it to the MATLAB path first):
%   >> adaptive_tunings

aggKp = 4; aggKi = 0.2; aggKd = 1;
consKp = 1; consKi = 0.05; consKd = 0.25;

pid = pid_controller(consKp, consKi, consKd, 0.1, 0, 255);
pid.set_mode(1, 0);

Setpoint = 100;
Input = 0;
plant_gain = 0.05;

N = 150;
t = (0:N-1)';
setpoint_h = zeros(N, 1);
input_h = zeros(N, 1);
output_h = zeros(N, 1);
mode_h = zeros(N, 1);

for i = 1:N
    gap = abs(Setpoint - Input); % distance away from setpoint
    if gap < 10
        % close to setpoint: use conservative tuning parameters
        pid.set_tunings(consKp, consKi, consKd);
        mode_h(i) = 0;
        mode_name = 'conservative';
    else
        % far from setpoint: use aggressive tuning parameters
        pid.set_tunings(aggKp, aggKi, aggKd);
        mode_h(i) = 100;
        mode_name = 'aggressive';
    end

    Output = pid.update(Setpoint, Input);
    Input = Input + (Output - Input) * plant_gain;

    setpoint_h(i) = Setpoint;
    input_h(i) = Input;
    output_h(i) = Output;

    fprintf('step %3d  %-12s Output=%7.3f  Input=%7.3f\n', i - 1, mode_name, Output, Input);
end

figure('Name', 'PID_AdaptiveTunings');
yyaxis left
plot(t, setpoint_h, 'LineWidth', 2, 'DisplayName', 'Setpoint');
hold on;
plot(t, input_h, 'LineWidth', 2, 'DisplayName', 'Input');
plot(t, output_h, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Output');
ylabel('value');

% The mode indicator is 0/100, which sits right on top of Input/Output
% (both live in roughly that same 0-255 range) - give it its own right-hand
% axis so it's a clearly visible step function instead of an invisible
% line that only flashes into view when it toggles.
yyaxis right
stairs(t, mode_h, 'LineWidth', 1.5, 'Color', [0.84 0.15 0.16], ...
       'DisplayName', 'Aggressive (100) / Conservative (0)');
ylim([-10 110]);
ylabel('mode');
hold off;

grid on;
xlabel('step');
title('PID Adaptive Tunings');
legend('Location', 'eastoutside');
