; The most trivial possible Roshambo player.

(define make-rocker
  (lambda ()
    (list .. 'rock (lambda (other-move) 'scissors))))
