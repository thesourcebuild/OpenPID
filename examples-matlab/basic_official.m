% Same scenario as basic.m (Kp=2, Ki=5, Kd=1, sample time 0.1s,
% setpoint 100, first-order plant with gain 0.05) but built entirely from
% MATLAB's own Control System Toolbox PID workflow instead of
% pid_controller.m: pid() to construct the controller, connect() to wire the
% closed loop by named signal, step() to simulate it. No manual per-step
% loop at all - this is the idiomatic MATLAB way to analyze a PID loop, and
% it's a genuinely different style from every other example in this repo.
%
% Not attempted here: adaptive_tunings (pid() is a fixed-parameter LTI
% object - it has no notion of retuning mid-simulation), p_on_measurement (the
% plain pid() object only implements proportional-on-error, not
% proportional-on-measurement), and relay_output (relay/time-
% proportioning control is a nonlinear hybrid scheme outside what feedback()
% /step() can represent). All three would need either Simulink or a
% hand-rolled per-step state loop, which stops being "the official API".
%
% Run from this directory (or add it to the MATLAB path first):
%   >> basic_official

Kp = 2; Ki = 5; Kd = 1;
Ts = 0.1; % sample time, seconds - matches pid_controller.m's sample_time
Setpoint = 100;
plant_gain = 0.05; % same first-order plant as basic.m

% pid_controller.m's plant is: Input[k+1] = Input[k] + gain*(Output[k] - Input[k]),
% i.e. Input[k+1] = (1-gain)*Input[k] + gain*Output[k]. As a discrete
% transfer function (one sample of computational delay from Output to
% Input, same as the manual loop): P(z) = gain / (z - (1-gain)).
P = tf(plant_gain, [1, -(1 - plant_gain)], Ts);
P.InputName = 'u';
P.OutputName = 'y';

% The official controller object. pid()'s 4th positional argument is the
% derivative filter time constant Tf, NOT the sample time - Ts has to be
% passed as a name-value pair to get a discrete controller.
%
% Tf must be > 0 here: with Tf=0 (pid()'s default - an ideal, unfiltered
% derivative) the discrete D-term is a plain forward difference, which is
% improper as a standalone discrete transfer function (isproper(C) is false
% before it's even wired to the plant), and step() refuses to simulate it
% even though the true closed loop is realizable. Filtering the derivative
% makes the controller itself proper, same as any real PID implementation
% (pid_controller.m does this too, via SetDerivativeFilter). pid()'s default
% "ForwardEuler" filter formula additionally requires Ts < 2*Tf for
% stability, so Tf can't be made arbitrarily small relative to Ts - using
% Tf = Ts comfortably satisfies that.
C = pid(Kp, Ki, Kd, Ts, 'Ts', Ts);
C.InputName = 'e';
C.OutputName = 'u';

% Wire the closed loop by named signal instead of feedback(): connect()
% builds one state-space realization of the whole loop directly, so both
% the plant output (y) and the controller output (u) come out of a single
% simulation, instead of needing feedback(C*P,1) and feedback(C,P)
% separately for each signal. (The Tf fix above is what makes step()
% accept this at all - connect() on its own hits the same improper-model
% error if C isn't proper to begin with.)
Sum = sumblk('e = r - y');
T = connect(P, C, Sum, 'r', {'y', 'u'});

N = 150;
t = (0:N-1)' * Ts;

% step() gives the *unit* step response; scale by Setpoint since these are
% linear systems (step to 100 = 100x the step to 1).
resp = Setpoint * step(T, t);
Input = resp(:, 1);
Output = resp(:, 2);
setpoint_h = Setpoint * ones(N, 1);

for i = 1:N
    fprintf('step %3d  Output=%7.3f  Input=%7.3f\n', i - 1, Output(i), Input(i));
end

figure('Name', 'PID_Basic_official');
plot(t / Ts, setpoint_h, 'LineWidth', 2, 'DisplayName', 'Setpoint');
hold on;
plot(t / Ts, Input, 'LineWidth', 2, 'DisplayName', 'Input');
plot(t / Ts, Output, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Output');
hold off;
grid on;
xlabel('step');
ylabel('value');
title('PID Basic (MATLAB pid()/feedback()/step())');
legend('Location', 'eastoutside');
