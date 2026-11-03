/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jcamarer <jcamarer@student.42urduliz.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/09 16:03:11 by jcamarer          #+#    #+#             */
/*   Updated: 2026/09/15 13:01:05 by jcamarer         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	request_dongle(t_coder *coder, t_dongle *dongle)
{
	t_request	request;

	pthread_mutex_lock(&dongle->mutex);
	request.coder_id = coder->id;
	if (coder->params->scheduler == FIFO)
		request.priority = get_time();
	if (coder->params->scheduler == EDF)
		request.priority = get_last_compile(coder)
			+ coder->params->time_to_burnout;
	heap_insert(&dongle->heap, request);
	while ((dongle->heap.requests[0].coder_id != coder->id
			|| dongle->status != STATUS_AVAILABLE) && check_stop(coder) == 0)
		pthread_cond_wait(&dongle->cond, &dongle->mutex);
	while (get_time() < dongle->last_release_time
		+ coder->params->dongle_cooldown && check_stop(coder) == 0)
	{
		pthread_mutex_unlock(&dongle->mutex);
		usleep(500);
		pthread_mutex_lock(&dongle->mutex);
	}
	heap_extract(&dongle->heap);
	if (check_stop(coder) == 0)
		dongle->status = STATUS_USING;
	dongle->status = STATUS_USING;
	pthread_mutex_unlock(&dongle->mutex);
}

static void	release_dongle(t_dongle *dongle)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->status = STATUS_AVAILABLE;
	dongle->last_release_time = get_time();
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}

static void	return_dongles(t_coder *coder)
{
	release_dongle(coder->left_dongle);
	release_dongle(coder->right_dongle);
}

static int	take_dongles(t_coder *coder)
{
	if (coder->id % 2 == 0)
	{
		request_dongle(coder, coder->left_dongle);
		print_status(coder, "has taken a dongle");
		request_dongle(coder, coder->right_dongle);
		print_status(coder, "has taken a dongle");
	}
	else
	{
		request_dongle(coder, coder->right_dongle);
		print_status(coder, "has taken a dongle");
		request_dongle(coder, coder->left_dongle);
		print_status(coder, "has taken a dongle");
	}
	if (check_stop(coder) == 1)
	{
		return_dongles(coder);
		return (1);
	}
	return (0);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;

	coder = (t_coder *)arg;
	if (coder->params->number_of_coders == 1)
	{
		request_dongle(coder, coder->left_dongle);
		print_status(coder, "has taken a dongle");
		while (check_stop(coder) == 0)
			usleep(1000);
		return (NULL);
	}
	if (coder->id % 2 != 0)
		usleep(1000);
	while (check_compiles(coder) < coder->params->number_of_compiles_required
		&& check_stop(coder) == 0)
	{
		if (take_dongles(coder) == 1)
			break ;
		do_compiling(coder);
		return_dongles(coder);
		do_debugging(coder);
		do_refactoring(coder);
	}
	return (NULL);
}
