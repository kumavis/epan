; This player uses the previous move (of both players) to predict the
; opponent's next move, then trump it.  We predict that he'll play the
; same as he did the last time we saw the same move-pair.

(define make-dc3
  (lambda ()

    (define unprintable (makeFlexMap run))
    (unprintable put 'paper 0)
    (unprintable put 'scissors 1)
    (unprintable put 'rock 2)

    (define printable (makeFlexMap run))
    (printable put 0 'paper)
    (printable put 1 'scissors)
    (printable put 2 'rock)

    (define prediction (makeFlexMap run))

    (define index
      (lambda (mine his)
	((his multiply 3) add mine)))

    (define predict
      (lambda (mine his)
	(prediction get
		    (index run mine his)
		    mine)))

    (define trump
      (lambda (move)
	((move add 1) modulo 3)))

    (define move
      (lambda (mine2 his2 mine1 his1)
	(prediction put (index run mine2 his2) his1)
	(trump run (predict run mine1 his1))))

    (define state (makeFlexMap run))
    (state put 'mine2 0)
    (state put 'his2  0)
    (state put 'mine1 0)

    (define answer
      (lambda (his1)
	((lambda (mine2 his2 mine1)	; Yechh!
	   ((lambda (result)
	      (state put 'mine2 mine1)
	      (state put 'his2  his1)
	      (state put 'mine1 result)
	      (printable get result))
	    (move run mine2 his2 mine1 his1)))
	 (state get mine2)
	 (state get his2)
	 (state get mine1))))

    (list run
	  (answer run 1)
	  (lambda (his-move) 
	    (answer run (unprintable get his-move))))))
